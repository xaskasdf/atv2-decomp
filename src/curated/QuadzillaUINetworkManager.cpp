/* QuadzillaUINetworkManager.cpp - curated reconstruction of TU
 * "QuadzillaUINetworkManager.cpp" (0x3140a0-0x319b0f, its name at
 * 0x43db90): the online and LAN connections (curated/network_connections.h)
 * - QuadzillaUINetworkManager (g_networkUI: the UI's network messages, the
 * game lists, the peers asked every 10 s), QuadzillaNetworkConnection (a
 * lobby server: its login's step machines, the heartbeat), the Medius
 * lobby (MediusNetworkConnection: the account, the chat channels, the
 * game list's pages) and the hosted game's MGCL session
 * (MGCLNetworkConnection), and LanNetworkConnection (the LAN's games,
 * found by broadcast and asked for their info). The chat's typed line and
 * its received lines (MediusChat, a LockedQueue), the chat headers'
 * packing and the TU's ContainerList.h / ContainerQueue.h copies close it.
 * QuadzillaFirstPersonArms.cpp ends before it; QuadzillaCameraFollow's
 * TU follows at 0x319b10.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/network_connections.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_network.h"  /* QuadzillaNetwork_*, NetCallback_*, Network_Update */
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_ui_pages.h" /* LobbyChat_*, ContainerList_Ptr_*, LanGame */
#include "curated/quadzilla_ui_event_handler.h" /* ContainerList_NetMessage_Remove */
#include "curated/memory_pool.h"        /* PSXEOLock_ctor, AutoLock_* */
#include "curated/parameter_block.h"    /* ParameterBlock_ctor/dtor */
#include "curated/ui.h"                 /* UIGlobalManager, UIManager */
#include "curated/psx_render.h"         /* Mem_*, memset, memcpy, snprintf, strcpy, strlen */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7df0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7e00 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004b7e10 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004b7e20 (not used) */

extern "C" char *strncpy(char *dst, const char *src, u32 n);                       /* 0x00370160 */
extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
extern void  qsort(void *base, u32 count, u32 size,
                   int (*compare)(const void *, const void *));                 /* FUN_0036dd98 */
extern int   GetThreadId(void);                                                 /* 0x0035a090 */
extern int   NetRpc_PollStatus(void);                                           /* 0x001cc190 */
/* libnet (not ours): the sessions, the messages, the LAN */
extern int   NetLib_00396788(s32 handle, s32 a, s32 b);                         /* 0x00396788 */
extern void  NetLib_003969a0(s32 *out, s32 addr);                               /* 0x003969a0 */
extern void  NetLib_00396aa0(void (*hostChanged)(s32, s32));                    /* 0x00396aa0 */
extern void  LanSock_AddrOf(void *out, const LanGame *game);                    /* 0x00396bc8 */
extern void  LanSock_LocalName(char *out);                                      /* 0x00396cd0 */
extern int   Net_GetTime(s32 *ms);                                              /* 0x00397410 */
extern int   NetLib_003974a0(s32 *state, s32 handle);                           /* 0x003974a0 the
                                                                                   connection's state */
extern int   NetLib_00397508(s32 *out, s32 handle);                             /* 0x00397508 */
extern void  LanSock_Send(s32 type, void *addr, s32 port, s32 socket, s32 size,
                          const void *data);                                   /* 0x00397b10 */
extern void  Net_SetBufferSizes(s32 send, s32 recv);                            /* 0x00399868 */
extern void  NetLib_00399928(void (*found)(const char *, s32));                 /* 0x00399928 the
                                                                                   LAN broadcast */
extern void  NetLib_0039a040(void *params);                                     /* 0x0039a040 */
extern int   NetLib_0039a0a0(void *params, void *out);                          /* 0x0039a0a0 join */
extern void  NetLib_0039a968(void *params);                                     /* 0x0039a968 */
extern int   NetLib_0039a9c0(void *params, void *out);                          /* 0x0039a9c0 host */
extern int   Net_SetPlayerActive(s32 handle, s32 on);                           /* 0x0039b2e8 */
extern int   NetLib_0039b420(s32 handle, const char *name, s32 a2, s32 a3, s32 host, s32 a5,
                             void (*joined)(void), void (*left)(s32, s32));     /* 0x0039b420 */
extern int   NetLib_0039b840(s32 handle);                                       /* 0x0039b840 */
extern void  NetLib_0039bcd0(s32 addrA, s32 addrB,
                             void (*done)(s32, const char *, s32));              /* 0x0039bcd0 */
extern void  NetLib_0039e748(void);                                             /* 0x0039e748 */
extern int   NetLib_0039e778(void);                                             /* 0x0039e778 the
                                                                                   pump's error */
extern int   NetLib_0039ea30(s32 handle);                                       /* 0x0039ea30 */
extern void  NetMsg_Begin(void);                                                /* 0x003a5440 */
extern void  NetMsg_AddField(void *base, void *field, s32 size, s32 count);     /* 0x003a5468 */
extern int   NetMsg_Register(s32 *id, s32 (*recv)(s32, s32, s32, const void *)); /* 0x003a5a78 */
/* the Medius library (not ours): requests answered through callbacks */
extern int   MediusLib_003ac758(void *callbacks, void *out);                    /* 0x003ac758 init */
extern void  Medius_GetSessionKey(char *out);                                   /* 0x003ac9f8 */
extern void  MediusLib_003acab8(void);                                          /* 0x003acab8 */
extern int   MediusLib_003acae0(void *request, void *out);                      /* 0x003acae0 connect */
extern void  MediusLib_003acce8(void);                                          /* 0x003acce8 */
extern int   MediusLib_003ace78(void *request);                                 /* 0x003ace78 user state */
extern int   MediusLib_003acf00(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003acf00 */
extern int   MediusLib_003ad050(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003ad050 */
extern int   MediusLib_003ad608(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003ad608 */
extern int   MediusLib_003ad778(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003ad778 chat */
extern int   MediusLib_003ad9f8(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003ad9f8 */
extern int   MediusLib_003adbb0(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003adbb0 */
extern void  MediusLib_003ae160(void *message);                                 /* 0x003ae160 */
extern int   MediusLib_003ae5a0(void *request);                                 /* 0x003ae5a0 */
extern int   MediusLib_003ae628(void *request);                                 /* 0x003ae628 */
extern int   MediusLib_003ae6c0(void *request);                                 /* 0x003ae6c0 */
extern int   MediusLib_003ae898(void *request, void (*done)(void));             /* 0x003ae898 */
extern int   MediusLib_003ae938(void *request, void (*done)(void));             /* 0x003ae938 */
extern int   MediusLib_003af090(void *request, void (*done)(void));             /* 0x003af090 */
extern void  MediusLib_003af5c8(void *request, s32 a1, const char *server, s32 port, s32 a4); /* 0x003af5c8 */
extern int   MediusLib_003af690(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003af690 */
/* the MGCL library (not ours) */
extern int   MgclLib_003b01c0(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003b01c0 */
extern int   MgclLib_003b02f8(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003b02f8 */
extern void  MgclLib_003b04d0(void);                                            /* 0x003b04d0 */
extern int   MgclLib_003b0548(void *request, void *out);                        /* 0x003b0548 connect */
extern void  MgclLib_003b0708(void);                                            /* 0x003b0708 */
extern int   MgclLib_003b0770(void *init, void *out);                           /* 0x003b0770 */
extern int   MgclLib_003b1688(void *info);                                      /* 0x003b1688 */
extern int   MgclLib_003b1b48(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003b1b48 */
extern int   MgclLib_003b1c58(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003b1c58 */
extern int   MgclLib_003b1d78(void *request, void (*done)(s32, s32, s32, const u8 *)); /* 0x003b1d78 */
extern void  MgclLib_003b1e60(void *request);                                   /* 0x003b1e60 */
extern void  MgclLib_003b1ea0(void *request, const char *server, s32 port, s32 a3,
                              void (*done)(s32));                               /* 0x003b1ea0 */

static const char kFile[] = "QuadzillaUINetworkManager.cpp";

GameObject *g_networkUI;                        /* 0x004b7e60 */
GameObject *g_mediusConnection;                 /* 0x004b7e68 */
GameObject *g_mgclConnection;                   /* 0x004b7e70 */
GameObject *g_lanConnection;                    /* 0x004b7e78 */
u8    g_netMessage[0x2c];                       /* 0x004b7e30 the UI's message (registered
                                                   here: +4, +5 bytes, +0xc a word, +0x14
                                                   0x18 bytes) */
s32   g_lanSocket = -1;                         /* 0x00408b60 the LAN query's message id */
s32   g_lanInfoMsg = -1;                        /* 0x00408b68 the LAN info's */
s32   g_netSession = -1;                        /* 0x00408b70 the UI message's id */

/* a key's character, plain and shifted (100 codes; -1 none) */
static const s8 s_keys[100] = {                 /* 0x0043da80 */
    -1, -1, -1, -1, 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o',
    'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', '0', -1, -1, -1, -1, ' ', '-', '=', '[', ']', '\\', -1, ';', '\'', '`', ',', '.',
    '/', -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, '/', '*', '-', '+', -1, '1', '2', '3', '4', '5', '6', '7', '8',
    '9', '0', '.'
};
static const s8 s_shiftKeys[100] = {            /* 0x0043daf0 */
    -1, -1, -1, -1, 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O',
    'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '!', '@', '#', '$', '%', '^', '&',
    '*', '(', ')', -1, -1, -1, -1, ' ', '_', '+', '{', '}', '|', -1, ':', '"', '~', '<', '>',
    '?', -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, '?', '*', '-', '+', -1, '1', '2', '3', '4', '5', '6', '7', '8',
    '9', '0', '.'
};

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define NET()                   ((PSXNetwork *)GAME()->network)
#define QNET()                  ((QuadzillaNetwork *)GAME()->network)
#define MEDIUS()                ((MediusNetworkConnection *)g_mediusConnection)
#define MGCL()                  ((MGCLNetworkConnection *)g_mgclConnection)
#define LAN()                   ((LanNetworkConnection *)g_lanConnection)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define PROFILE_NAME()          ((const char *)SETTINGS()->profiles[0])
#define PSXNET_SLOT_RESOLVE     0x74    /* the network's (host, char *addr) */
#define UIM_PAGE_QUIT           0xf4    /* a page's Quit (QuadzillaUIPage slot 59) */
#define APP_ID                  0x282c
#define SECONDS(s)              ((float)(s))

/* the requests' common head: the message id ("1"), the session key */
#define REQ_HEAD(r, conn) \
    (snprintf((r)->id, 0x15, "1"), \
     snprintf((r)->sessionKey, 0x11, (conn)->base.session.sessionKey))

#define QUIUNM_VTABLE           (QuadzillaUINetworkManager_vtable)
#define QNC_VTABLE              (QuadzillaNetworkConnection_vtable)
#define MEDIUS_VTABLE           (MediusNetworkConnection_vtable)
#define MGCL_VTABLE             (MGCLNetworkConnection_vtable)
#define LAN_VTABLE              (LanNetworkConnection_vtable)

/* the TU's ContainerList.h / ContainerQueue.h copies (at its end) */
ContainerQueue *ContainerQueue_Item_ctor(ContainerQueue *self);
void  ContainerQueue_Item_Clear(ContainerQueue *self);
ContainerList *ContainerList_Query_ctor(ContainerList *self);
int   ContainerList_Query_Init(ContainerList *self, s32 capacity, s32 growBy);
void  ContainerList_Query_Get(u8 *out, ContainerList *self, s32 i);
void  ContainerList_Query_Clear(ContainerList *self);
ContainerList *ContainerList_Listener_ctor(ContainerList *self);
int   ContainerList_Listener_Init(ContainerList *self, s32 capacity, s32 growBy);
int   ContainerList_Listener_AddUnique(ContainerList *self, void *item);
int   ContainerList_Listener_Remove(ContainerList *self, void *item);
void *ContainerList_Listener_Get(ContainerList *self, s32 i);
ContainerList *ContainerList_NetGame_ctor(ContainerList *self);
int   ContainerList_NetGame_Init(ContainerList *self, s32 capacity, s32 growBy);
void  ContainerList_NetGame_Sort(ContainerList *self, int (*compare)(const void *, const void *));
void  ContainerList_NetGame_Clear(ContainerList *self);
ContainerList *ContainerList_Peer_ctor(ContainerList *self);
int   ContainerList_Peer_Init(ContainerList *self, s32 capacity, s32 growBy);
int   ContainerList_Query_Add(ContainerList *self, const u8 *item);
void *ContainerQueue_Item_Pop(ContainerQueue *self);
void  ContainerQueue_Item_Push(ContainerQueue *self, void *item);
int   ContainerList_Query_Grow(ContainerList *self, s32 capacity);
int   ContainerList_Listener_Grow(ContainerList *self, s32 capacity);

/* ======================================== QuadzillaUINetworkManager */

/* 0x003140a0 (128 B) */
QuadzillaUINetworkManager *QuadzillaUINetworkManager_ctor(QuadzillaUINetworkManager *volatile self,
                                                          int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = QUIUNM_VTABLE;
    ContainerList_Ptr_ctor(&self->messages);
    ContainerList_NetGame_ctor(&self->gamesA);
    ContainerList_NetGame_ctor(&self->gamesB);
    self->pollTime = 10.0f;
    {
        QuadzillaUINetworkManager *s = self;

        g_networkUI = &s->base;
        ContainerList_Ptr_Init(&s->messages, 5, 0x10);
    }
    return self;
}

/* 0x00314120 (308 B) the messages left freed (each removed while the
   index goes on, as the original); the Medius lists let go */
QuadzillaUINetworkManager *QuadzillaUINetworkManager_dtor(QuadzillaUINetworkManager *self,
                                                          short flag)
{
    void *m;
    s32 i;

    if (self != NULL) {
        self->base.vptr = QUIUNM_VTABLE;
        g_networkUI = NULL;
        for (i = 0; i < self->messages.count; i++) {
            m = ContainerList_Ptr_Get(&self->messages, i);
            if (m != NULL) {
                Mem_Delete(m);
                ContainerList_NetMessage_Remove(&self->messages, m);
            }
        }
        if (g_mediusConnection != NULL) {
            GO_CALL(g_mediusConnection, NC_SLOT_REFRESH, void (*)(GameObject *))(g_mediusConnection);
            MediusNetworkConnection_SetLists(MEDIUS(), NULL, NULL);
        }
        if (&self->gamesB != NULL)
            Mem_FreeUntagged(self->gamesB.items);
        if (&self->gamesA != NULL)
            Mem_FreeUntagged(self->gamesA.items);
        if (&self->messages != NULL)
            Mem_FreeUntagged(self->messages.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00314260 (68 B) vtable slot 10: the game lists' room */
QuadzillaUINetworkManager *QuadzillaUINetworkManager_Initialize(QuadzillaUINetworkManager *self)
{
    ContainerList_NetGame_Init(&self->gamesA, 5, 0x10);
    ContainerList_NetGame_Init(&self->gamesB, 5, 0x10);
    return self;
}

/* 0x003142b0 (40 B) mode's players made (the network's). 1 */
int QuadzillaUINetworkManager_Start(GameObject *self, s32 mode)
{
    QuadzillaNetwork_AllocPlayers(QNET(), mode);
    return 1;
}

/* 0x003142e0 (300 B) the network opened for the mode (online the Medius
   lobby's application, LAN's), 64 KB buffers; online the Medius and MGCL
   connections reset. The network's state: up, or down on a failure. 1 */
int QuadzillaUINetworkManager_Connect(GameObject *self)
{
    QuadzillaUINetworkManager *ui = (QuadzillaUINetworkManager *)self;
    PSXNetwork *net = NET();

    if (net->mode == NETMODE_ONLINE) {
        if (!PSXNetwork_Open(net, APP_ID, 4))
            return 0;
    } else if (net->mode == NETMODE_LAN && !PSXNetwork_Open(net, 0x2782, 4)) {
        return 0;
    }
    Net_SetBufferSizes(0x10000, 0x10000);
    if (NET()->mode == NETMODE_ONLINE) {
        if (!MediusNetworkConnection_Reset(MEDIUS(), &ui->gamesA, &ui->gamesB, 0)) {
            NET()->state = PSXNET_STATE_DOWN;
            return 0;
        }
        if (!MGCLNetworkConnection_Reset(MGCL(), NULL, NULL, 0)) {
            NET()->state = PSXNET_STATE_DOWN;
            return 0;
        }
    }
    NET()->state = PSXNET_STATE_UP;
    return 1;
}

/* 0x00314410 (136 B) config connected; with no network mode (i.LINK) it
   is opened at once. 0 otherwise (as the original tests every mode) */
int QuadzillaUINetworkManager_Open(GameObject *self, s32 config)
{
    s32 mode;

    if (QuadzillaNetwork_Connect(QNET(), config)) {
        if (!((mode = NET()->mode) == NETMODE_ONLINE || mode == NETMODE_LAN || mode != NETMODE_NONE))
            return QuadzillaUINetworkManager_Opened(self, SETTINGS()->local.host);
    } else {
        return 0;
    }
    return 0;
}

/* 0x003144a0 (76 B) the game lists handed to the Medius connection,
   none to MGCL's */
void QuadzillaUINetworkManager_Reset(GameObject *self)
{
    QuadzillaUINetworkManager *ui = (QuadzillaUINetworkManager *)self;

    if (g_mediusConnection != NULL)
        MediusNetworkConnection_SetLists(MEDIUS(), &ui->gamesA, &ui->gamesB);
    if (g_mgclConnection != NULL)
        MGCLNetworkConnection_SetLists(MGCL(), NULL, NULL);
}

/* 0x003144f0 (376 B) the messages registered: the UI's (g_netMessage),
   the LAN's query (an address) and info (LanGameInfo; its first field
   given as the query's buffer). Whether all were */
int QuadzillaUINetworkManager_RegisterMessages(GameObject *self)
{
    char query[0x10];
    LanGameInfo info;

    NetMsg_Begin();
    NetMsg_AddField(g_netMessage, g_netMessage + 4, 1, 1);
    NetMsg_AddField(g_netMessage, g_netMessage + 5, 1, 1);
    NetMsg_AddField(g_netMessage, g_netMessage + 0xc, 4, 1);
    NetMsg_AddField(g_netMessage, g_netMessage + 0x14, 0x18, 1);
    if (NetMsg_Register(&g_netSession, NetCallback_QueueMessage) != 0)
        return 0;
    NetMsg_Begin();
    NetMsg_AddField(query, query, 1, 0x10);
    if (NetMsg_Register(&g_lanSocket, LanNetworkConnection_OnQuery) != 0)
        return 0;
    NetMsg_Begin();
    NetMsg_AddField(query, query, 1, 0x10);     /* the query's buffer (as the original) */
    NetMsg_AddField(&info, &info.closed, 4, 4);
    NetMsg_AddField(&info, &info.players, 4, 4);
    NetMsg_AddField(&info, info.name, 1, 0x40);
    NetMsg_AddField(&info, &info.kind, 4, 4);
    return (NetMsg_Register(&g_lanInfoMsg, LanNetworkConnection_OnInfo) != 0) ^ 1;
}

/* 0x00314670 (96 B) the network's host set (host); this console's
   addresses from the RPC's info. 1 */
int QuadzillaUINetworkManager_Opened(GameObject *self, s32 host)
{
    PSXNetwork_SetMode(NET(), host);
    NetRpc_PollStatus();
    SETTINGS()->local.addrB = g_netLocalInfo[1];
    SETTINGS()->local.addrA = g_netLocalInfo[0];
    return 1;
}

/* 0x003146d0 (424 B) vtable slot 12: online, the network pumped; a lost
   network (or a failed connection) quits the page shown; every 10 s each
   peer's value asked */
int QuadzillaUINetworkManager_Tick(QuadzillaUINetworkManager *self, float dt)
{
    PSXNetwork *net;
    s32 i;

    if (SETTINGS()->network) {
        Network_Update(0);
        if (((UIManager *)((UIGlobalManager *)GAME()->uiManager)->page)->firstTick == 0 && NET() != NULL &&
            (NET()->mode == NETMODE_ONLINE || NET()->mode == NETMODE_LAN) &&
            (NET()->error == 1 ||
             (NET()->mode == NETMODE_ONLINE &&
              (MEDIUS()->base.failed != 0 || MGCL()->base.failed != 0))))
            GO_CALL(((UIManager *)((UIGlobalManager *)GAME()->uiManager)->page)->page, UIM_PAGE_QUIT, void (*)(GameObject *))(((UIManager *)((UIGlobalManager *)GAME()->uiManager)->page)->page);
        net = NET();
        if (net != NULL && (net->mode == NETMODE_ONLINE || net->mode == NETMODE_LAN) &&
            self->pollTime > 0.0f && (self->pollTime -= dt) <= 0.0f) {
            for (i = 0; i < 3; i++) {
                if (SETTINGS()->peers[i].used)
                    NetLib_0039bcd0(SETTINGS()->peers[i].addrA, SETTINGS()->peers[i].addrB,
                                    NetCallback_PeerPing);
            }
            self->pollTime = 10.0f;
        }
    }
    return GameObject_Tick(&self->base, dt);
}

/* ======================================= QuadzillaNetworkConnection */

/* 0x00314880 (180 B) not up; reset (its own Reset) */
QuadzillaNetworkConnection *QuadzillaNetworkConnection_ctor(QuadzillaNetworkConnection *volatile self)
{
    GameObject_ctor(&self->base, 1);
    self->base.vptr = QNC_VTABLE;
    NetTimer_ctor(&self->keepAlive);
    NetTimer_ctor(&self->heartbeat);
    NetTimer_ctor(&self->stepTimer);
    ContainerList_Peer_ctor(&self->peers);
    SBIT_OF(self->flags, 0, 2) = 0;
    GO_CALL(self, NC_SLOT_RESET, int (*)(QuadzillaNetworkConnection *, ContainerList *,
                                         ContainerList *))(self, NULL, NULL);
    ContainerList_Peer_Init(&self->peers, 5, 0x10);
    return self;
}

/* 0x00314940 (116 B) */
QuadzillaNetworkConnection *QuadzillaNetworkConnection_dtor(QuadzillaNetworkConnection *self,
                                                            short flag)
{
    if (self != NULL) {
        self->base.vptr = QNC_VTABLE;
        if (&self->peers != NULL)
            Mem_FreeUntagged(self->peers.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x003149c0 (184 B) vtable slot 27: logged out - every step back to
   its start, no handle, the lists (games, next). 1 */
int QuadzillaNetworkConnection_Reset(QuadzillaNetworkConnection *self, ContainerList *games,
                                     ContainerList *next)
{
    self->netState = 0;
    self->world = -1;
    self->user[0] = 0;
    self->userId = -1;
    self->action = NCA_NONE;
    self->loginStep = 0;
    self->connectState = 0;
    self->accountState = 0;
    self->field_125 = 0;
    self->nameState = 0;
    self->loginState = 0;
    self->field_128 = 0;
    self->field_129 = 0;
    self->field_12a = 0;
    self->field_12b = 0;
    self->field_12c = 0;
    self->listState = 0;
    self->listRefresh = 5;
    self->status = NCS_IDLE;
    self->listResult = 4;
    self->field_134 = 4;
    self->field_135 = 4;
    self->joinStep = 0;
    self->joinSub = 0;
    self->badLogin = 0;
    self->handle = -1;
    self->games = games;
    self->gamesNext = next;
    SBIT_OF(self->flags, 0, 0) = 0;
    SBIT_OF(self->flags, 0, 1) = 0;
    self->failed = 0;
    return 1;
}

/* 0x00314a80 (20 B) vtable slot 28: a login asked. 1 */
int QuadzillaNetworkConnection_Login(QuadzillaNetworkConnection *self)
{
    self->action = NCA_LOGIN;
    self->loginAction = 5;
    return 1;
}

/* 0x00314aa0 (16 B) vtable slot 29: an account's creation asked. 1 */
int QuadzillaNetworkConnection_Create(QuadzillaNetworkConnection *self)
{
    self->action = NCA_CREATE;
    return 1;
}

/* 0x00314ab0 (16 B) vtable slot 30. 1 */
int QuadzillaNetworkConnection_Slot30(QuadzillaNetworkConnection *self)
{
    return 1;
}

/* 0x00314ac0 (96 B) vtable slot 31: both lists emptied; the list asked
   again */
void QuadzillaNetworkConnection_Refresh(QuadzillaNetworkConnection *self)
{
    if (self->games != NULL)
        GO_CALL(self, NC_SLOT_CLEAR_LIST, void (*)(QuadzillaNetworkConnection *, ContainerList *))(
            self, self->games);
    if (self->gamesNext != NULL)
        GO_CALL(self, NC_SLOT_CLEAR_LIST, void (*)(QuadzillaNetworkConnection *, ContainerList *))(
            self, self->gamesNext);
    self->listState = 0;
}

/* 0x00314b20 (128 B) vtable slot 33: list's games deleted, the list
   emptied */
void QuadzillaNetworkConnection_ClearList(QuadzillaNetworkConnection *self, ContainerList *list)
{
    s32 *game;
    s32 i;

    if (list != NULL) {
        for (i = 0; i < list->count; i++) {
            game = ContainerList_Game_Get(list, i);
            if (game != NULL)
                Mem_Delete(game);
        }
        ContainerList_NetGame_Clear(list);
    }
    self->listState = 0;
}

/* 0x00314ba0 (304 B) vtable slot 32: the library's session on this
   console's handle ("MyClientName"; the host's if it hosts): the peers'
   joins and leaves, its address, the host's changes. Whether it began */
int QuadzillaNetworkConnection_StartSession(QuadzillaNetworkConnection *self)
{
    float period;
    u32 rate;

    if (NetLib_0039b420(SETTINGS()->local.addrA, "MyClientName", 1, 1,
                        (SETTINGS()->local.host == 1) ? 1 : 0, 0, NetCallback_PeerJoined,
                        NetCallback_PeerLeft) != 0)
        return 0;
    if (NET()->link == PSXNET_DEVICE_MODEM)
        period = 66.667f;
    else
        period = 66.667f;
    rate = (u32)period;
    NetLib_00396788(SETTINGS()->local.addrA, rate, rate);
    NetLib_003969a0(&SETTINGS()->local.addrB, SETTINGS()->local.addrA);
    NetLib_00396aa0(NetCallback_HostChanged);
    return 1;
}

/* 0x00314cd0 (92 B) vtable slot 12: the network pumped, the login's
   steps (slot 34), the library connection's state; the children's */
int QuadzillaNetworkConnection_Tick(QuadzillaNetworkConnection *self, float dt)
{
    Network_Update(0);
    GO_CALL(self, NC_SLOT_UPDATE, void (*)(QuadzillaNetworkConnection *))(self);
    NetLib_003974a0(&self->netState, self->handle);
    return GameObject_Tick(&self->base, dt);
}

/* 0x00314d30 (104 B) vtable slot 36: the server's address resolved (the
   name not used, nor the block, as the original), port 10075 */
int QuadzillaNetworkConnection_ReadConfig(QuadzillaNetworkConnection *self, const char *name)
{
    ParameterBlock pb;
    int r;

    ParameterBlock_ctor(&pb);
    self->port = 0x275b;
    r = GO_CALL(GAME()->network, PSXNET_SLOT_RESOLVE, int (*)(GameObject *, const char *, char *))(
        GAME()->network, "atv2-prod2.pdonline.scea.com", self->server);
    ParameterBlock_dtor(&pb, -1);
    return r;
}

/* ================================================= the chat's helpers */

/* 0x00314da0 (76 B) a key code's character (shifted with modifiers bits
   0-1); -1 none */
s32 Keyboard_CharOf(s32 code, s32 modifiers)
{
    if ((u32)code > 99)
        return -1;
    if (!((modifiers & 3)))
        return s_keys[code];
    return s_shiftKeys[code];
}

/* 0x00314df0 (88 B) name in 8 chars, '#'-padded */
void NetName_Pack(const char *name, char *out)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (name[i] == 0)
            break;
        out[i] = name[i];
    }
    for (; i < 8; i++)
        out[i] = '#';
}

/* 0x00314e50 (68 B) NetName_Pack undone */
void NetName_Unpack(const char *in, char *out)
{
    s32 i;

    i = 0;
    do {
        if (in[i] == '#')
            break;
        out[i] = in[i];
        i++;
    } while (i < 8);
    out[i] = 0;
}

/* 0x00314ea0 (80 B) value in five bytes of 7 bits (bit 7 set: never 0) */
void NetInt_Pack(s32 value, u8 *out)
{
    out[0] = (u8)((value & 0x7f) | 0x80);
    out[1] = (u8)(((value >> 7) & 0x7f) | 0x80);
    out[2] = (u8)(((value >> 14) & 0x7f) | 0x80);
    out[3] = (u8)(((value >> 21) & 0x7f) | 0x80);
    out[4] = (u8)(((value >> 28) & 0xf) | 0x80);
}

/* 0x00314ef0 (80 B) NetInt_Pack undone */
void NetInt_Unpack(const char *in, s32 *out)
{
    *out = ((s32)in[0] & 0x7f) | (((s32)in[1] & 0x7f) << 7) | (((s32)in[2] & 0x7f) << 14) |
           (((s32)in[3] & 0x7f) << 21) | (((s32)in[4] & 0xf) << 28);
}

/* 0x00314f40 (204 B) a chat line's header (0x15 B): the channel, the
   name, the game (CHAT_GAME's; else '#'s) */
void ChatHeader_Pack(s32 channel, s32 game, const char *name, char *out)
{
    s32 i;

    out[0] = (char)channel;
    NetName_Pack(name, out + 1);
    if (channel == CHAT_GAME) {
        NetInt_Pack(game, (u8 *)out + 9);
    } else {
        for (i = 9; i < 0x14; i++)
            out[i] = '#';
    }
    out[0x14] = 0;
}

/* 0x00315010 (112 B) ChatHeader_Pack undone */
void ChatHeader_Unpack(const char *in, s32 *channel, s32 *game, char *name)
{
    *channel = in[0];
    NetName_Unpack(in + 1, name);
    if (*channel == CHAT_GAME)
        NetInt_Unpack(in + 9, game);
    else
        *game = 0;
}

/* 0x00315080 (80 B) empty, its lock made */
LockedQueue *LockedQueue_ctor(LockedQueue *volatile self)
{
    void *p;

    ContainerQueue_Item_ctor(&self->queue);
    p = Mem_New(0x18, kFile, 0x20e);
    if (p != NULL)
        p = (__typeof__(p))(struct Lock *)PSXEOLock_ctor(p);
    self->lock = (__typeof__(self->lock))p;
    return self;
}

/* 0x003150d0 (108 B) its items deleted, the lock (not its dtor) */
LockedQueue *LockedQueue_dtor(LockedQueue *self, short flag)
{
    if (self != NULL) {
        LockedQueue_Clear(self);
        Mem_Delete(self->lock);
        if (self != NULL)
            ContainerQueue_Item_Clear(&self->queue);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00315140 (88 B) item queued, locked */
void LockedQueue_Push(LockedQueue *self, void *item)
{
    AutoLock al;

    AutoLock_ctor(&al, GetThreadId(), self->lock);
    ContainerQueue_Item_Push(&self->queue, item);
    AutoLock_dtor(&al, -1);
}

/* the queue holds nothing (inlined) */
static inline int LockedQueue_Empty(LockedQueue *self)
{
    return self->queue.count == 0;
}

/* 0x003151a0 (120 B) the oldest item, locked; NULL none */
void *LockedQueue_Pop(LockedQueue *self)
{
    AutoLock al;
    void *item;

    AutoLock_ctor(&al, GetThreadId(), self->lock);
    if (LockedQueue_Empty(self)) {
        AutoLock_dtor(&al, -1);
        return NULL;
    }
    item = ContainerQueue_Item_Pop(&self->queue);
    AutoLock_dtor(&al, -1);
    return item;
}

/* 0x00315220 (76 B) every item deleted (unlocked) */
void LockedQueue_Clear(LockedQueue *self)
{
    while ((self->queue.count == 0) == 0)
        Mem_Delete(ContainerQueue_Item_Pop(&self->queue));
}

/* 0x00315270 (212 B) name's chat ("Default") on channel, nothing typed;
   its view (the first profile's) */
MediusChat *MediusChat_ctor(MediusChat *volatile self, const char *name, s32 channel)
{
    void *p;

    LockedQueue_ctor(&self->lines);
    if (name != NULL)
        strncpy(self->name, name, 9);
    else
        strcpy(self->name, "Default");
    self->game = 0;
    self->channel = channel;
    self->wait = 0.0f;
    ChatInput_Clear(self);
    p = Mem_New(0x94, kFile, 0x23b);
    if (p != NULL)
        p = (__typeof__(p))LobbyChat_ctor((LobbyChat *)p, PROFILE_NAME(), self);
    self->view = (__typeof__(self->view))p;
    return self;
}

/* 0x00315350 (100 B) */
MediusChat *MediusChat_dtor(MediusChat *self, short flag)
{
    if (self != NULL) {
        LobbyChat_dtor(self->view, 1);
        LockedQueue_dtor(&self->lines, -1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x003153c0 (20 B) the typed line emptied */
void ChatInput_Clear(void *self)
{
    MediusChat *chat = (MediusChat *)self;

    chat->length = 0;
    chat->text[chat->length] = 0;
}

/* 0x003153e0 (48 B) c typed (0x3f at most) */
void ChatInput_AddChar(void *self, s32 c)
{
    MediusChat *chat = (MediusChat *)self;
    s32 n = chat->length;

    if (n < 0x3f) {
        chat->length = n + 1;
        chat->text[n] = (char)c;
        chat->text[chat->length] = 0;
    }
}

/* 0x00315410 (36 B) the last character rubbed out */
void ChatInput_DelChar(void *self)
{
    MediusChat *chat = (MediusChat *)self;

    if (chat->length > 0) {
        chat->text[--chat->length] = 0;
    }
}

/* 0x00315440 (100 B) the typed line sent on its channel (the first
   profile's name in its header), emptied */
void ChatInput_Send(void *self)
{
    MediusChat *chat = (MediusChat *)self;
    char head[0x20];

    if (chat->length != 0) {
        ChatHeader_Pack(chat->channel, chat->game, PROFILE_NAME(), head);
        MediusNetworkConnection_SendChat(MEDIUS(), head, chat->text);
        ChatInput_Clear(self);
    }
}

/* 0x003154b0 (8 B) the typed line */
char *ChatInput_Text(void *self)
{
    return (char *)self;
}

/* 0x003154c0 (148 B) a line received (header, text): shown when on this
   chat's channel (the game's, CHAT_GAME) */
void MediusChat_Receive(void *list, const u8 *r, const u8 *data)
{
    char name[9];
    s32 channel;
    s32 game;

    ChatHeader_Unpack((const char *)r, &channel, &game, name);
    if (channel == ((MediusChat *)list)->channel) {
        switch (channel) {
        case CHAT_GAME:
            if (game != ((MediusChat *)list)->game)
                break;
        case CHAT_RACE:
        case CHAT_FREESTYLE:
            LobbyChat_Add(((MediusChat *)list)->view, name, (const char *)data);
            break;
        }
    }
}

/* 0x00315560 (64 B) the race channel (its view emptied) */
void MediusChat_JoinRaceChannel(void *self)
{
    MediusChat *chat = (MediusChat *)self;

    if (chat->channel != CHAT_RACE) {
        chat->game = 0;
        chat->channel = CHAT_RACE;
        ChatInput_Clear(self);
        LobbyChat_Clear(chat->view);
    }
}

/* 0x003155a0 (64 B) the freestyle channel */
void MediusChat_JoinFreestyleChannel(void *self)
{
    MediusChat *chat = (MediusChat *)self;

    if (chat->channel != CHAT_FREESTYLE) {
        chat->game = 0;
        chat->channel = CHAT_FREESTYLE;
        ChatInput_Clear(self);
        LobbyChat_Clear(chat->view);
    }
}

/* 0x003155e0 (88 B) game's channel */
void MediusChat_JoinGameChannel(void *selfp, s32 game)
{
    MediusChat *chat = (MediusChat *)selfp;

    if (chat->channel != CHAT_GAME || game != chat->game) {
        chat->game = game;
        chat->channel = CHAT_GAME;
        ChatInput_Clear(chat);
        LobbyChat_Clear(chat->view);
    }
}

/* 0x00315640 (8 B) a received message queued */
void MediusChat_Queue(void *list, void *item)
{
    LockedQueue_Push(&((MediusChat *)list)->lines, item);
}

/* 0x00315650 (8 B) the queued messages dropped */
void ChatInput_Close(void *self)
{
    LockedQueue_Clear(&((MediusChat *)self)->lines);
}

/* 0x00315660 (8 B) the channel requests' answer */
void MediusChat_ChannelDone(void)
{
}

/* the channel request: leave (1) or join (0) */
static inline void MediusChat_Channel(s32 leave)
{
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x13];          /* +0x15 */
        s32  leave;                     /* +0x28 */
    } req;

    strncpy(req.id, "1", 0x15);
    Medius_GetSessionKey(req.sessionKey);
    req.leave = leave;
    MediusLib_003af090(&req, MediusChat_ChannelDone);
}

/* 0x00315670 (72 B) the chat channel left */
void ChatInput_Leave(void *self)
{
    MediusChat_Channel(1);
}

/* 0x003156c0 (68 B) the chat channel joined */
void ChatInput_Join(void *self)
{
    MediusChat_Channel(0);
}

/* 0x00315710 (56 B) the next received line shown every 2 s */
void MediusChat_Tick(MediusChat *self, float dt)
{
    self->wait -= dt;
    if (self->wait < 0.0f) {
        self->wait = 0.0f;
        MediusChat_ShowNext(self);
    }
}

/* 0x00315750 (112 B) the oldest received line shown (the first
   profile's name: as the original), deleted */
void MediusChat_ShowNext(MediusChat *self)
{
    u8 *msg = (u8 *)LockedQueue_Pop(&self->lines);

    if (msg != NULL) {
        MediusLib_003ae160(msg);
        LobbyChat_Add(self->view, PROFILE_NAME(), (const char *)msg + 0x30);
        Mem_Delete(msg);
        self->wait = 2.0f;
    }
}

/* 0x003157c0 (228 B) qsort's order for the games: the full ones (or the
   open state 3) after the others (two players a game over a modem; it
   reads +0x44 and +0x48 of what qsort hands it, as the original) */
int MediusGame_Compare(const void *a, const void *b)
{
    s32 aFull, bFull;

    if (NET()->link == PSXNET_DEVICE_MODEM) {
        if (!(*(const s32 *)((const u8 *)a + 0x44) < 2) || *(const s32 *)((const u8 *)a + 0x48) == 3)
            aFull = 1;
        else
            aFull = 0;
        if (!(*(const s32 *)((const u8 *)b + 0x44) < 2) || *(const s32 *)((const u8 *)b + 0x48) == 3)
            bFull = 1;
        else
            bFull = 0;
    } else {
        if (!(*(const s32 *)((const u8 *)a + 0x44) < 4) || *(const s32 *)((const u8 *)a + 0x48) == 3)
            aFull = 1;
        else
            aFull = 0;
        if (!(*(const s32 *)((const u8 *)b + 0x44) < 4) || *(const s32 *)((const u8 *)b + 0x48) == 3)
            bFull = 1;
        else
            bFull = 0;
    }
    if (aFull < bFull)
        return -1;
    return bFull < aFull;
}

/* ========================================= MediusNetworkConnection */

/* 0x003158b0 (128 B) the chat on the race channel */
GameObject *MediusNetworkConnection_ctor(GameObject *volatile obj)
{
    void *p;

    QuadzillaNetworkConnection_ctor(&((MediusNetworkConnection *)obj)->base);
    ((MediusNetworkConnection *)obj)->base.base.vptr = MEDIUS_VTABLE;
    ((MediusNetworkConnection *)obj)->field_2c8 = 0;
    p = Mem_New(0x74, kFile, 0x307);
    if (p != NULL)
        p = (__typeof__(p))MediusChat_ctor((MediusChat *)p, PROFILE_NAME(), CHAT_RACE);
    ((MediusNetworkConnection *)obj)->chat = (__typeof__(((MediusNetworkConnection *)obj)->chat))p;
    ((MediusNetworkConnection *)obj)->sorting = 0;
    return obj;
}

/* 0x00315930 (120 B) */
MediusNetworkConnection *MediusNetworkConnection_dtor(MediusNetworkConnection *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = MEDIUS_VTABLE;
        g_mediusConnection = NULL;
        MediusChat_dtor(self->chat, 1);
        QuadzillaNetworkConnection_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x003159b0 (360 B) the base's reset, no account, the list's first
   page; unless quiet the server read and (once) the library initialized
   with the list and MGCL callbacks. -1 (as the original) when it is up */
int MediusNetworkConnection_Reset(MediusNetworkConnection *self, ContainerList *games,
                                  ContainerList *next, s32 quiet)
{
    struct {
        void (*listEvent)(s32, s32, s32, const u8 *);
        void (*none)(void);
        void (*none2)(void);
        void (*mgclSession)(s32, s32, s32, const u8 *);
        s32  flags;
    } init;
    u8 out[4];

    QuadzillaNetworkConnection_Reset(&self->base, games, next);
    self->lobby = -1;
    memset(self->accountName, 0, 0x20);
    memset(self->accountPass, 0, 0x20);
    self->kind = -1;
    self->inSession = 0;
    NetTimer_Start(&self->base.heartbeat, 10.0f);
    self->page = 1;
    self->count = 0;
    self->sorting = 0;
    if (quiet == 0 &&
        GO_CALL(self, NC_SLOT_READ_CONFIG, int (*)(MediusNetworkConnection *, const char *))(
            self, "Medius")) {
        if (!(SBIT_OF(self->base.flags, 0, 2))) {
            init.listEvent = NetCallback_ListEvent;
            init.none = NetCallback_None;
            init.none2 = NetCallback_None2;
            init.mgclSession = NetCallback_MgclSession;
            init.flags = 0x42;
            if (MediusLib_003ac758(&init, out) != 0)
        SBIT_OF(self->base.flags, 0, 2) = 0;
    else
        SBIT_OF(self->base.flags, 0, 2) = 1;
        }
    } else {
        SBIT_OF(self->base.flags, 0, 2) = 0;
    }
    return SBIT_OF(self->base.flags, 0, 2);
}

/* 0x00315b20 (172 B) online the sessions left and closed (this
   console's, the connection's); Medius disconnected and closed; reset
   quietly */
void MediusNetworkConnection_Disconnect(GameObject *obj)
{
    MediusNetworkConnection *self = (MediusNetworkConnection *)obj;

    if (NET()->mode == NETMODE_ONLINE) {
        NetLib_0039b840(SETTINGS()->local.addrA);
        NetLib_0039ea30(SETTINGS()->local.addrA);
        NetLib_0039b840(self->base.handle);
        NetLib_0039ea30(self->base.handle);
    }
    MediusLib_003acce8();
    MediusLib_003acab8();
    SBIT_OF(self->base.flags, 0, 2) = 0;
    MediusNetworkConnection_Reset(self, self->base.games, self->base.gamesNext, 1);
}

/* 0x00315bd0 (12 B) */
void MediusNetworkConnection_SetLists(MediusNetworkConnection *self, ContainerList *games,
                                      ContainerList *next)
{
    self->base.games = games;
    self->base.gamesNext = next;
}

/* 0x00315be0 (244 B) vtable slot 12: logged in, the list kept fresh, the
   peer's value watched (15 s without it: failed), the heartbeat, the
   chat's lines; the base's */
int MediusNetworkConnection_Tick(MediusNetworkConnection *self, float dt)
{
    if (self->base.handle >= 0 && self->base.status == NCS_DONE && self->base.failed == 0) {
        MediusNetworkConnection_UpdateList(self);
        if (self->base.handle >= 0 && self->base.failed == 0) {
            switch (QuadzillaNetwork_PeerValue(QNET(), self->base.handle)) {
            case 0:
                NetTimer_Start(&self->base.keepAlive, 15.0f);
                break;
            default:
                NetTimer_Tick(&self->base.keepAlive, dt);
                break;
            }
            if (NetTimer_Expired(&self->base.keepAlive))
                self->base.failed = 1;
        }
        GO_CALL(self, NC_SLOT_HEARTBEAT, void (*)(MediusNetworkConnection *, s32))(self, 0);
        MediusChat_Tick(self->chat, dt);
    }
    return QuadzillaNetworkConnection_Tick(&self->base, dt);
}

/* 0x00315ce0 (640 B) the login's steps: connect, the session's name,
   the account (a1: 0 logs an existing one in; as the original passes its
   a1, 0 from Update), connect again with the session, the lobby's
   channel. The step's status (NCS_*); the network lost or the server
   failed: 3 */
s32 MediusNetworkConnection_LoginStep(MediusNetworkConnection *self, s32 a1, s32 noAccount,
                                      s32 create)
{
    QuadzillaNetworkConnection *c = &self->base;
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x11];          /* +0x15 */
        u8   pad26[2];
        s32  type;                      /* +0x28 8 */
        s32  a;                         /* +0x2c 2 */
        s32  b;                         /* +0x30 0 */
    } req;
    u8 r;
    s32 rc;

    if (NET()->error == 1 || c->failed != 0) {
        c->status = NCS_FAILED;
        return NCS_FAILED;
    }
    switch (c->loginStep) {
    case 10:
        c->loginStep = 0;
        c->status = NCS_BUSY;
        return 0;
    case 0:
        c->loginStep = 1;
        c->status = NCS_BUSY;
        c->connectState = 0;
        return 0;
    case 1:
        r = MediusNetworkConnection_ConnectStep(self);
        if (r == 1) {
            c->status = NCS_BUSY;
            c->loginStep = 2;
            c->nameState = 0;
            return 0;
        }
        if (r == 3) {
            c->status = r;
            c->badLogin = 1;
            c->loginStep = 9;
            return 3;
        }
        return r;
    case 2:
        r = MediusNetworkConnection_NameStep(self);
        if (r == 1) {
            c->status = NCS_BUSY;
            c->loginStep = 3;
            c->loginState = 0;
            return 0;
        }
        c->status = (u8)r;
        return r;
    case 3:
        r = MediusNetworkConnection_AccountStep(self, 1);
        if (r == 1) {
            c->status = NCS_BUSY;
            c->loginStep = 5;
            c->connectState = 1;
            return 0;
        }
        c->status = (u8)r;
        return r;
    case 5:
        r = MediusNetworkConnection_ConnectStep(self);
        if (r == 1) {
            c->status = NCS_BUSY;
            c->loginStep = 6;
            return 0;
        }
        if (r == 3) {
            c->status = r;
            c->badLogin = 1;
            c->loginStep = 9;
            return 3;
        }
        return r;
    case 6:
        c->status = NCS_BUSY;
        memset(&req, 0, 0x34);
        snprintf(req.id, 0x15, "1");
        snprintf(req.sessionKey, 0x11, c->session.sessionKey);
        req.type = 8;
        req.a = 2;
        req.b = 0;
        rc = MediusLib_003ae898(&req, (void (*)(void))NetCallback_MediusLogoff);
        Network_Update(0);
        Network_Update(0);
        Network_Update(0);
        if (rc != 0) {
            c->loginStep = 9;
            return 3;
        }
        c->loginStep = 7;
        return 0;
    case 7:
        c->status = NCS_BUSY;
        Network_Update(0);
        return 0;
    case 8:
        c->status = NCS_DONE;
        return 1;
    default:
        return 3;
    }
}

/* 0x00315f60 (332 B) the server's connection: made (or made again with
   the session), waited for (30 s); on the second pass the user's state
   online and the chat's channel left */
s32 MediusNetworkConnection_ConnectStep(MediusNetworkConnection *self)
{
    QuadzillaNetworkConnection *c = &self->base;

    switch (c->connectState) {
    case 0:
        MediusNetworkConnection_Connect(self);
        if (c->connectState == 0xb)
            return 3;
        NetTimer_Start(&c->stepTimer, 30.0f);
        return 0;
    case 1:
        MediusNetworkConnection_Reconnect(self);
        if (c->connectState == 0xb)
            return 3;
        NetTimer_Start(&c->stepTimer, 30.0f);
        return 0;
    case 6:
    case 2:
        Network_Update(0);
        NetTimer_Update(&c->stepTimer);
        if (NetTimer_Expired(&c->stepTimer)) {
            c->connectState = 0xb;
            return 3;
        }
        return 0;
    case 3:
        if (c->loginStep == 5) {
            snprintf(self->stateName, 0x11, c->session.sessionKey);
            self->userState = 1;
            MediusLib_003ace78(self->stateName);
            self->userState = 0;
            ChatInput_Leave(self->chat);
        }
        return 1;
    case 0xb:
    default:
        return 3;
    }
}

/* 0x003160b0 (180 B) the server connected (its address and port) */
void MediusNetworkConnection_Connect(MediusNetworkConnection *self)
{
    struct {
        u8   info[0x9c];                /* +0x00 */
        void (*done)(s32);              /* +0x9c */
        s32  a;                         /* +0xa0 */
        s32  b;                         /* +0xa4 */
    } req;
    u8 out[8];
    int r;

    memset(&req, 0, 0xa8);
    memset(out, 0, 8);
    MediusLib_003af5c8(&req, 0, self->base.server, self->base.port, 1);
    req.done = NetCallback_MediusConnected;
    req.a = 0;
    req.b = 0;
    r = MediusLib_003acae0(&req, out);
    Network_Update(0);
    NetLib_0039e748();
    NetLib_0039e748();
    if (r != 0)
        self->base.connectState = 0xb;
    else
        self->base.connectState = 2;
}

/* a request's word stored through its address: the original's inline asm
   (the value's register first, then the address's) */
#define REQ_SET_WORD(dst, v) \
    { \
        s32 v_ = (v); \
        s32 *p_ = &(dst); \
        asm { sw v_, 0(p_) } \
    }

/* 0x00316170 (216 B) the session's name asked (30 s) */
s32 MediusNetworkConnection_NameStep(MediusNetworkConnection *self)
{
    QuadzillaNetworkConnection *c = &self->base;
    struct {
        char id[0x15];                  /* +0x00 */
        u8   pad15[3];
        s32  a;                         /* +0x18 1 */
    } req;

    switch (c->nameState) {
    case 0:
        NetTimer_Start(&c->stepTimer, 30.0f);
        c->nameState = 2;
        snprintf(req.id, 0x15, "1");
        REQ_SET_WORD(req.a, 1);
        MediusLib_003acf00(&req, NetCallback_MediusName);
        return 0;
    case 2:
        Network_Update(0);
        NetTimer_Update(&c->stepTimer);
        if (NetTimer_Expired(&c->stepTimer)) {
            c->nameState = 4;
            return 3;
        }
        return 0;
    case 1:
        return 1;
    default:
        return 3;
    }
}

/* 0x00316250 (368 B) the server connected again with the session */
void MediusNetworkConnection_Reconnect(MediusNetworkConnection *self)
{
    struct {
        NetSession session;             /* +0x00 */
        void (*done)(s32);              /* +0x9c */
        s32  a;                         /* +0xa0 */
        s32  b;                         /* +0xa4 */
    } req;
    u8 out[8];

    memset(&req, 0, 0xa8);
    memset(out, 0, 8);
    MediusLib_003acce8();
    req.session = self->base.session;
    req.done = NetCallback_MediusConnected;
    req.a = 0;
    req.b = 0;
    if (MediusLib_003acae0(&req, out) != 0)
        self->base.connectState = 0xb;
    else
        self->base.connectState = 2;
}

/* 0x003163c0 (396 B) the account logged in (create 0: its name and
   password) or made (the first profile's name); waited for (30 s) */
s32 MediusNetworkConnection_AccountStep(MediusNetworkConnection *self, s32 create)
{
    QuadzillaNetworkConnection *c = &self->base;
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x11];          /* +0x15 */
        char name[0x12a];               /* +0x26 */
    } account;
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x11];          /* +0x15 */
        char name[0x20];                /* +0x26 */
        char password[0x20];            /* +0x46 */
    } login;

    switch (c->loginState) {
    case 0:
        c->loginState = 3;
        self->lastStatus = 0;
        NetTimer_Start(&c->stepTimer, 30.0f);
        if (create != 0) {
            snprintf(account.id, 0x15, "1");
            snprintf(account.name, 0x20, PROFILE_NAME());
            snprintf(account.sessionKey, 0x11, c->session.sessionKey);
            if (MediusLib_003ad608(&account, NetCallback_MediusLogin) != 0)
                c->loginState = 4;
        } else {
            snprintf(login.id, 0x15, "1");
            snprintf(login.sessionKey, 0x11, c->session.sessionKey);
            snprintf(login.name, 0x20, self->accountName);
            snprintf(login.password, 0x20, self->accountPass);
            if (MediusLib_003ad050(&login, NetCallback_MediusLogin) != 0)
                c->loginState = 4;
        }
        return 0;
    case 3:
        Network_Update(0);
        NetTimer_Update(&c->stepTimer);
        if (NetTimer_Expired(&c->stepTimer)) {
            c->loginState = 4;
            return 3;
        }
        return 0;
    case 1:
        return 1;
    case 4:
    default:
        return 3;
    }
}

/* 0x00316550 (652 B) the game list: the lobby's channel joined, the
   games of the kind counted (the lot, sorted, up to 200; else pages of
   50), the page asked. NCS_* */
s32 MediusNetworkConnection_ListStep(MediusNetworkConnection *self)
{
    QuadzillaNetworkConnection *c = &self->base;
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x10];          /* +0x15 */
        u8   end;                       /* +0x25 */
        u8   pad26[2];
        s32  appId;                     /* +0x28 */
    } channel;
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x10];          /* +0x15 */
        u8   end;                       /* +0x25 */
        u8   pad26[2];
        s32  appId;                     /* +0x28 */
        u16  page;                      /* +0x2c */
        u16  pageSize;                  /* +0x2e */
    } list;
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x11];          /* +0x15 */
        u8   pad26[2];
        s32  type;                      /* +0x28 8 */
    } count;
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x11];          /* +0x15 */
        u8   pad26[2];
        s32  type;                      /* +0x28 8 */
        s32  a;                         /* +0x2c 2 */
        s32  b;                         /* +0x30 0 */
    } page;

    switch (c->listState) {
    case 0:
        c->listState = 1;
        return 0;
    case 1:
        snprintf(channel.id, 0x15, "1");
        snprintf(channel.sessionKey, 0x11, c->session.sessionKey);
        channel.appId = APP_ID;
        channel.end = 0;
        MediusLib_003af690(&channel, NetCallback_MediusJoined);
        c->listState = 2;
        return 0;
    case 2:
        Network_Update(0);
        return 0;
    case 3:
        if (self->count < 0xc9) {
            self->sorting = 1;
            self->page = 1;
            list.pageSize = (u16)self->count;
            memset(&count, 0, 0x2c);
            snprintf(count.id, 0x15, "1");
            snprintf(count.sessionKey, 0x11, c->session.sessionKey);
            count.type = 8;
            MediusLib_003ae938(&count, NULL);
            MediusConnection_00317290(&c->base, (NET()->link == PSXNET_DEVICE_MODEM) ? 2 : 1, NULL);
            Network_Update(0);
            Network_Update(0);
            Network_Update(0);
        } else {
            self->sorting = 0;
            list.pageSize = 0x32;
            memset(&page, 0, 0x34);
            snprintf(page.id, 0x15, "1");
            snprintf(page.sessionKey, 0x11, c->session.sessionKey);
            page.type = 8;
            page.b = 0;
            page.a = 2;
            MediusLib_003ae898(&page, NULL);
            MediusConnection_00317290(&c->base, (NET()->link == PSXNET_DEVICE_MODEM) ? 2 : 1, NULL);
            Network_Update(0);
            Network_Update(0);
            Network_Update(0);
        }
        c->listState = 4;
        snprintf(list.id, 0x15, "1");
        snprintf(list.sessionKey, 0x11, c->session.sessionKey);
        list.end = 0;
        list.appId = APP_ID;
        list.page = (u16)self->page;
        MediusLib_003adbb0(&list, NetCallback_GameList);
        return 0;
    case 4:
        Network_Update(0);
        return 0;
    case 5:
        MediusNetworkConnection_SwapLists(self);
        return 1;
    default:
        return 3;
    }
}

/* 0x003167e0 (72 B) the list filled (sorted when it is the lot) made the
   one shown */
void MediusNetworkConnection_SwapLists(MediusNetworkConnection *self)
{
    ContainerList *t;

    if (self->sorting != 0)
        ContainerList_NetGame_Sort(self->base.gamesNext, MediusGame_Compare);
    t = self->base.games;
    self->base.games = self->base.gamesNext;
    self->base.gamesNext = t;
}

/* 0x00316830 (80 B) the next page (a full page of 50 shown; paged
   lists), the list asked again */
void MediusNetworkConnection_NextPage(GameObject *obj)
{
    MediusNetworkConnection *self = (MediusNetworkConnection *)obj;

    if (self->sorting == 0 && self->base.games != NULL && self->base.games->count == 0x32) {
        self->page++;
        if (self->base.listRefresh == 5)
            self->base.listRefresh = 0;
    }
}

/* 0x00316880 (64 B) the page before */
void MediusNetworkConnection_PrevPage(GameObject *obj)
{
    MediusNetworkConnection *self = (MediusNetworkConnection *)obj;

    if (self->sorting == 0 && 1 < self->page) {
        self->page--;
        if (self->base.listRefresh == 5)
            self->base.listRefresh = 0;
    }
}

/* 0x003168c0 (48 B) past the first page: the page before */
void MediusNetworkConnection_BackPage(GameObject *obj)
{
    if (1 < ((MediusNetworkConnection *)obj)->page)
        MediusNetworkConnection_PrevPage(obj);
}

/* 0x003168f0 (748 B) game joined: the account's game made (step), the
   library joined with the session (the connections' callbacks); this
   console in the game: its handle, the session, the user's state, the
   heartbeat. 1 done */
int MediusConnection_JoinGame(MediusNetworkConnection *self, s32 game)
{
    struct {
        u8   head[4];                   /* +0x00 */
        s32  type;                      /* +0x04 4 */
        NetSession session;             /* +0x08 */
        void (*joined)(s32, s32, s32, s32); /* +0xa4 */
        s32  a;                         /* +0xa8 */
        void (*peerJoined)(s32, s32, const char *); /* +0xac */
        void (*peerLeft)(s32, s32);     /* +0xb0 */
    } params;
    s32 out[3];
    s32 r;
    s32 id;

    self->base.accountState = 0;
    NetTimer_Start(&self->base.stepTimer, 30.0f);
    do {
        r = MediusNetworkConnection_JoinStep(self, game);
    } while (r == 0);
    if (r == 1) {
        NetLib_0039a040(&params);
        params.session = self->base.session;
        params.type = 4;
        params.a = 0;
        params.joined = QuadzillaNetwork_OnConnected;
        params.peerJoined = QuadzillaNetwork_OnPeerJoined;
        params.peerLeft = QuadzillaNetwork_OnPeerLeft;
        r = NetLib_0039a0a0(&params, out);
        id = out[2];
        if (r != 0)
            return 0;
        NetTimer_Start(&self->base.stepTimer, 30.0f);
        do {
            if (NetLib_0039e778() != 0)
                return 0;
            Network_Update(0);
            NetTimer_Update(&self->base.stepTimer);
            if (NetLib_003974a0(&self->base.netState, id) != 0)
                return 0;
            if (NetTimer_Expired(&self->base.stepTimer)) {
                NetLib_0039ea30(id);
                self->base.netState = 3;
            }
        } while (self->base.netState == 2);
        if (self->base.netState != 1)
            return 0;
        SETTINGS()->local.used = 1;
        SETTINGS()->network = 1;
        Net_SetPlayerActive(0, 1);
        SETTINGS()->local.addrA = id;
        if (!(!GO_CALL(self, NC_SLOT_START_SESSION, int (*)(MediusNetworkConnection *))(self))) {
            self->inSession = 1;
            self->base.world = game;
            PSXNetwork_SetMode(NET(), 0);
            GO_CALL(self, NC_SLOT_HEARTBEAT, void (*)(MediusNetworkConnection *, s32))(self, 1);
            NetTimer_Start(&self->base.heartbeat, 10.0f);
            return 1;
        }
        return 0;
    }
    return 0;
}

/* 0x00316be0 (244 B) the game's join asked for game (30 s) */
s32 MediusNetworkConnection_JoinStep(MediusNetworkConnection *self, s32 game)
{
    QuadzillaNetworkConnection *c = &self->base;
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x13];          /* +0x15 */
        s32  game;                      /* +0x28 */
        char password[0x20];            /* +0x2c "" */
        s32  a;                         /* +0x4c 2 */
        u8   pad50[0x30];
    } req;

    switch (c->accountState) {
    case 0:
        c->accountState = 6;
        snprintf(req.id, 0x15, "1");
        snprintf(req.sessionKey, 0x11, c->session.sessionKey);
        snprintf(req.password, 0x20, "");
        req.game = game;
        REQ_SET_WORD(req.a, 2);
        return (!(MediusLib_003ad9f8(&req, NetCallback_MediusAccount) != 0)) ? 0 : 3;
    case 6:
        Network_Update(0);
        NetTimer_Update(&c->stepTimer);
        if (NetTimer_Expired(&c->stepTimer)) {
            c->accountState = 3;
            return 3;
        }
        return 0;
    case 7:
        return 1;
    default:
        return 3;
    }
}

/* 0x00316ce0 (264 B) the game left: this console's session left and
   closed, the user's state left then in the game (as the original), out
   of the session; MGCL's join and the settings' network reset. 1 done */
int MediusConnection_LeaveGame(GameObject *obj)
{
    MediusNetworkConnection *self = (MediusNetworkConnection *)obj;

    if (NetLib_0039b840(SETTINGS()->local.addrA) != 0)
        return 0;
    if (NetLib_0039ea30(SETTINGS()->local.addrA) != 0)
        return 0;
    snprintf(self->stateName, 0x11, self->base.session.sessionKey);
    self->userState = 2;
    MediusLib_003ace78(self->stateName);
    Network_Update(0);
    Network_Update(0);
    Network_Update(0);
    self->userState = 1;
    MediusLib_003ace78(self->stateName);
    self->inSession = 0;
    Network_Update(0);
    Network_Update(0);
    Network_Update(1);
    MGCL()->joinState = 0;
    MGCL()->joinResult = 4;
    self->base.accountState = 0;
    QuadzillaSettings_ResetNetwork(SETTINGS());
    SETTINGS()->network = 1;
    return 1;
}

/* 0x00316df0 (124 B) a chat line (head, text) sent */
void MediusNetworkConnection_SendChat(MediusNetworkConnection *self, const char *head,
                                      const char *text)
{
    struct {
        char head[0x14];                /* +0x00 */
        u8   headEnd;                   /* +0x14 */
        char sessionKey[0x10];          /* +0x15 */
        u8   keyEnd;                    /* +0x25 */
        u8   pad26[2];
        s32  type;                      /* +0x28 1 */
        char text[0x3f];                /* +0x2c */
        u8   textEnd;                   /* +0x6b */
    } req;

    strncpy(req.head, head, 0x15);
    strncpy(req.sessionKey, self->base.session.sessionKey, 0x11);
    strncpy(req.text, text, 0x40);
    req.type = 1;
    req.headEnd = 0;
    req.keyEnd = 0;
    req.textEnd = 0;
    MediusLib_003ad778(&req, NetCallback_ChatMessage);
}

/* 0x00316e70 (96 B) the user's state left, then in the game */
void MediusConnection_Reset(GameObject *obj)
{
    MediusNetworkConnection *self = (MediusNetworkConnection *)obj;

    snprintf(self->stateName, 0x11, self->base.session.sessionKey);
    self->userState = 2;
    MediusLib_003ace78(self->stateName);
    snprintf(self->stateName, 0x11, self->base.session.sessionKey);
    self->userState = 1;
    MediusLib_003ace78(self->stateName);
}

/* 0x00316ed0 (260 B) vtable slot 35: logged in and in a session, every
   10 s (or forced, as the original's always false test) the server told
   the world and the user's state online */
void MediusNetworkConnection_Heartbeat(MediusNetworkConnection *self, s32 force)
{
    s32 ms;

    if (self->base.status == NCS_DONE && self->inSession != 0) {
        NetTimer_Update(&self->base.heartbeat);
        if (NetTimer_Expired(&self->base.heartbeat) ||
            (force != 0 && !(10.0f - *(float *)&self->base.heartbeat <= 3000.0f))) {
            snprintf(self->statName, 0x11, self->base.session.sessionKey);
            snprintf(self->statText, 0x100, "");
            self->statWorld = self->base.world;
            MediusLib_003ae5a0(self->statName);
            Net_GetTime(&ms);
            snprintf(self->stateName, 0x11, self->base.session.sessionKey);
            self->userState = 0;
            MediusLib_003ace78(self->stateName);
            NetTimer_Start(&self->base.heartbeat, 10.0f);
            NetLib_0039e748();
        }
    }
}

/* 0x00316fe0 (188 B) the list asked again when refresh is wanted (slot
   33 clears the list filled) */
void MediusNetworkConnection_UpdateList(MediusNetworkConnection *self)
{
    QuadzillaNetworkConnection *c = &self->base;

    switch (c->listRefresh) {
    case 0:
        c->field_129 = 0;
        c->listRefresh = 1;
        GO_CALL(self, NC_SLOT_CLEAR_LIST, void (*)(MediusNetworkConnection *, ContainerList *))(
            self, c->gamesNext);
        break;
    case 1:
        c->listResult = (u8)MediusNetworkConnection_ListStep(self);
        switch (c->listResult) {
        case 0:
            break;
        case 1:
            c->listRefresh = 5;
            break;
        case 2:
            c->listRefresh = 0;
            break;
        case 3:
            c->listRefresh = 0;
            break;
        }
        break;
    case 5:
        break;
    }
}

/* 0x003170a0 (328 B) vtable slot 34: the asked login (or account's
   creation, then its login) stepped */
void MediusNetworkConnection_Update(MediusNetworkConnection *self)
{
    QuadzillaNetworkConnection *c = &self->base;
    u8 r;

    switch (c->action) {
    case NCA_LOGIN:
        c->action = NCA_LOGGING_IN;
        c->loginStep = 0;
        break;
    case NCA_LOGGING_IN:
        r = MediusNetworkConnection_LoginStep(self, 0, strlen(self->accountName) == 0, 0);
        switch (r) {
        case 0:
            break;
        case 1:
        case 4:
            c->action = NCA_NONE;
            break;
        case 2:
        case 3:
        default:
            c->action = NCA_NONE;
            break;
        }
        break;
    case NCA_CREATE:
        c->action = NCA_CREATING;
        c->loginStep = 0;
        break;
    case NCA_CREATING:
        r = MediusNetworkConnection_LoginStep(self, 0, strlen(self->accountName) == 0, 1);
        switch (r) {
        case 0:
            break;
        case 1:
        case 4:
            c->action = NCA_NONE;
            break;
        case 2:
        case 3:
        default:
            c->loginStep = 10;
            break;
        }
        break;
    case NCA_NONE:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    }
}

/* 0x003171f0 (152 B) the lobby's channel of kind joined (done answers).
   Whether it was asked */
int MediusConnection_003171f0(GameObject *obj, s32 kind, void (*done)(void))
{
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x13];          /* +0x15 */
        s32  type;                      /* +0x28 6 */
        s32  a;                         /* +0x2c 2 */
        s32  kind;                      /* +0x30 */
    } req;

    ((MediusNetworkConnection *)obj)->kind = kind;
    memset(&req, 0, 0x34);
    snprintf(req.id, 0x15, "1");
    snprintf(req.sessionKey, 0x11, ((MediusNetworkConnection *)obj)->base.session.sessionKey);
    req.type = 6;
    req.a = 2;
    req.kind = kind;
    return (MediusLib_003ae898(&req, done) != 0) ^ 1;
}

/* 0x00317290 (148 B) the lobby's games' kind set ("2"); whether asked */
int MediusConnection_00317290(GameObject *obj, s32 kind, void (*done)(void))
{
    MediusNetworkConnection *self = (MediusNetworkConnection *)obj;
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x13];          /* +0x15 */
        s32  type;                      /* +0x28 9 */
        s32  a;                         /* +0x2c 2 */
        s32  kind;                      /* +0x30 */
    } req;

    memset(&req, 0, 0x34);
    snprintf(req.id, 0x15, "2");
    snprintf(req.sessionKey, 0x11, self->base.session.sessionKey);
    req.type = 9;
    req.a = 2;
    req.kind = kind;
    return (MediusLib_003ae898(&req, done) != 0) ^ 1;
}

/* 0x00317330 (160 B) the lobby's channel left; whether asked */
int MediusConnection_00317330(MediusNetworkConnection *self, void (*done)(void))
{
    struct {
        char id[0x15];                  /* +0x00 */
        char sessionKey[0x13];          /* +0x15 */
        s32  type;                      /* +0x28 6 */
    } req;
    int r;

    self->kind = -1;
    memset(&req, 0, 0x2c);
    snprintf(req.id, 0x15, "1");
    snprintf(req.sessionKey, 0x11, self->base.session.sessionKey);
    req.type = 6;
    r = MediusLib_003ae938(&req, done);
    Network_Update(0);
    Network_Update(0);
    Network_Update(1);
    return (r != 0) ^ 1;
}

/* =========================================== MGCLNetworkConnection */

/* 0x003173d0 (52 B) */
GameObject *MGCLNetworkConnection_ctor(GameObject *obj)
{
    MGCLNetworkConnection *self = (MGCLNetworkConnection *)obj;

    QuadzillaNetworkConnection_ctor(&self->base);
    self->base.base.vptr = MGCL_VTABLE;
    return obj;
}

/* 0x00317410 (104 B) */
MGCLNetworkConnection *MGCLNetworkConnection_dtor(MGCLNetworkConnection *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = MGCL_VTABLE;
        g_mgclConnection = NULL;
        QuadzillaNetworkConnection_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00317480 (388 B) the base's reset, the game's fields; unless quiet
   the server read and (once) the library initialized (the join requests'
   callback). -1 (as the original) when it is up */
int MGCLNetworkConnection_Reset(MGCLNetworkConnection *self, ContainerList *games,
                                ContainerList *next, s32 quiet)
{
    struct {
        s32  a;                         /* +0x00 */
        s32  b;                         /* +0x04 */
        s32  c;                         /* +0x08 */
        s8   (*joinRequest)(s32, s32, s32, const char *); /* +0x0c */
        s32  d;                         /* +0x10 */
        s32  e;                         /* +0x14 */
        s32  players;                   /* +0x18 4 */
        s32  appId;                     /* +0x1c */
    } init;
    u8 out[4];

    QuadzillaNetworkConnection_Reset(&self->base, games, next);
    self->joinResult = 4;
    self->field_1a2 = 4;
    self->joinState = 0;
    self->lobbyId = -1;
    self->sessionId = -1;
    self->base.endState = 0;
    self->gameInfo[0] = 0;
    self->field_1b6 = 1;
    self->field_1b8 = 0x100;
    self->field_1ba = 0;
    self->players16 = 0;
    self->field_1c0 = 0;
    self->hostName[0] = 0;
    self->gameId = -1;
    self->players = 0;
    self->gameName[0] = 0;
    self->gameText[0] = 0;
    self->field_320 = 1;
    self->maxPlayers = 4;
    self->field_328 = 1;
    self->field_32c = 1;
    self->channel = 0;
    self->lobby = -1;
    self->full = -1;
    self->field_33c = -1;
    self->open = 1;
    if (quiet == 0 &&
        GO_CALL(self, NC_SLOT_READ_CONFIG, int (*)(MGCLNetworkConnection *, const char *))(
            self, "MGCL")) {
        if (!(SBIT_OF(self->base.flags, 0, 2))) {
            init.joinRequest = NetCallback_MgclJoinRequest;
            init.a = 0;
            init.players = 4;
            init.b = 0;
            init.appId = APP_ID;
            init.c = 0;
            init.d = 0;
            init.e = 0;
            if (MgclLib_003b0770(&init, out) != 0)
        SBIT_OF(self->base.flags, 0, 2) = 0;
    else
        SBIT_OF(self->base.flags, 0, 2) = 1;
        }
    } else {
        SBIT_OF(self->base.flags, 0, 2) = 0;
    }
    return SBIT_OF(self->base.flags, 0, 2);
}

/* 0x00317610 (92 B) MGCL disconnected and closed; reset quietly */
void MGCLNetworkConnection_Disconnect(GameObject *obj)
{
    MGCLNetworkConnection *self = (MGCLNetworkConnection *)obj;

    MgclLib_003b0708();
    MgclLib_003b04d0();
    SBIT_OF(self->base.flags, 0, 2) = 0;
    MGCLNetworkConnection_Reset(self, NULL, NULL, 1);
}

/* 0x00317670 (12 B) */
void MGCLNetworkConnection_SetLists(MGCLNetworkConnection *self, ContainerList *games,
                                    ContainerList *next)
{
    self->base.games = games;
    self->base.gamesNext = next;
}

/* 0x00317680 (80 B) a game hosted as name; the settings' network reset
   when it fails. Whether it was */
int MGCLConnection_CreateGame(GameObject *self, const char *name)
{
    if (MGCLNetworkConnection_Host((MGCLNetworkConnection *)self, name) != 0)
        return 1;
    QuadzillaSettings_ResetNetwork(SETTINGS());
    SETTINGS()->network = 1;
    return 0;
}

/* 0x003176d0 (240 B) vtable slot 12: logged in, the heartbeat, the
   peer's value watched (15 s without it: failed), the session id's
   request stepped; the base's */
int MGCLNetworkConnection_Tick(MGCLNetworkConnection *self, float dt)
{
    if (self->base.handle >= 0 && self->base.status == NCS_DONE && self->base.failed == 0) {
        GO_CALL(self, NC_SLOT_HEARTBEAT, void (*)(MGCLNetworkConnection *, s32))(self, 0);
        switch (QuadzillaNetwork_PeerValue(QNET(), self->base.handle)) {
        case 0:
            NetTimer_Start(&self->base.keepAlive, 15.0f);
            break;
        default:
            NetTimer_Tick(&self->base.keepAlive, dt);
            break;
        }
        if (NetTimer_Expired(&self->base.keepAlive))
            self->base.failed = 1;
        if (self->base.joinStep != 0 && MGCLNetworkConnection_JoinStep(self) == 3)
            self->base.joinStep = 0;
    }
    return QuadzillaNetworkConnection_Tick(&self->base, dt);
}

/* 0x003177c0 (464 B) the login's steps: connect, the session's name, the
   login, connect again with the session. NCS_*; the network lost or the
   server failed: 3 */
s32 MGCLNetworkConnection_LoginStep(MGCLNetworkConnection *self, s32 a1)
{
    QuadzillaNetworkConnection *c = &self->base;
    u8 r;

    if (NET()->error == 1 || c->failed != 0) {
        c->status = NCS_FAILED;
        return 3;
    }
    switch (c->loginStep) {
    case 10:
        c->status = NCS_BUSY;
        c->loginStep = 0;
        return 0;
    case 0:
        c->status = NCS_BUSY;
        c->loginStep = 1;
        c->connectState = 0;
        return 0;
    case 1:
        r = MGCLNetworkConnection_ConnectStep(self);
        if (r == 1) {
            c->status = NCS_BUSY;
            c->loginStep = 2;
            c->nameState = 0;
            return 0;
        }
        if (r == 3) {
            c->status = r;
            c->badLogin = 1;
            c->loginStep = 10;
            return 0;
        }
        return r;
    case 2:
        r = MGCLNetworkConnection_NameStep(self);
        if (r == 1) {
            c->status = NCS_BUSY;
            c->loginStep = 3;
            c->loginState = 0;
            return 0;
        }
        c->status = r;
        return r;
    case 3:
        r = MGCLNetworkConnection_LoginStateStep(self);
        if (r == 1) {
            c->status = NCS_BUSY;
            c->loginStep = 5;
            c->connectState = 1;
            return 0;
        }
        c->status = r;
        return r;
    case 5:
        r = MGCLNetworkConnection_ConnectStep(self);
        if (r == 1) {
            c->status = NCS_BUSY;
            c->loginStep = 6;
            return 0;
        }
        c->status = r;
        return r;
    case 6:
        c->status = NCS_DONE;
        return 1;
    default:
        return 3;
    }
}

/* 0x00317990 (272 B) the server's connection (or again with the
   session), waited for (30 s) */
s32 MGCLNetworkConnection_ConnectStep(MGCLNetworkConnection *self)
{
    QuadzillaNetworkConnection *c = &self->base;

    switch (c->connectState) {
    case 0:
        MGCLNetworkConnection_Connect(self);
        if (c->connectState == 0xb)
            return 3;
        NetTimer_Start(&c->stepTimer, 30.0f);
        return 0;
    case 1:
        MGCLNetworkConnection_Reconnect(self);
        if (c->connectState == 0xb)
            return 3;
        NetTimer_Start(&c->stepTimer, 30.0f);
        return 0;
    case 6:
    case 2:
        Network_Update(0);
        NetTimer_Update(&c->stepTimer);
        if (NetTimer_Expired(&c->stepTimer)) {
            c->connectState = 0xb;
            return 3;
        }
        return 0;
    case 3:
        return 1;
    default:
    case 0xb:
        return 3;
    }
}

/* 0x00317aa0 (104 B) the server connected */
void MGCLNetworkConnection_Connect(MGCLNetworkConnection *self)
{
    u8 req[0xac];
    u8 out[4];

    MgclLib_003b1e60(req);
    MgclLib_003b1ea0(req, self->base.server, self->base.port, 1, NetCallback_MgclConnected);
    if (MgclLib_003b0548(req, out) != 0)
        self->base.connectState = 0xb;
    else
        self->base.connectState = 2;
}

/* 0x00317b10 (252 B) the session's name asked (30 s) */
s32 MGCLNetworkConnection_NameStep(MGCLNetworkConnection *self)
{
    QuadzillaNetworkConnection *c = &self->base;
    struct {
        char id[0x15];                  /* +0x00 */
        u8   pad15[3];
        s32  a;                         /* +0x18 0 */
        s32  appId;                     /* +0x1c */
        s32  b;                         /* +0x20 2 */
        u8   c;                         /* +0x24 */
        u8   pad25[0xf];
        s32  d;                         /* +0x34 */
    } req;

    switch (c->nameState) {
    case 0:
        memset(&req, 0, 0x38);
        c->nameState = 2;
        NetTimer_Start(&c->stepTimer, 30.0f);
        snprintf(req.id, 0x15, "1");
        req.appId = APP_ID;
        req.a = 0;
        REQ_SET_WORD(req.b, 2);
        req.c = 0;
        req.d = 0;
        MgclLib_003b02f8(&req, NetCallback_MgclName);
        return 0;
    case 2:
        Network_Update(0);
        NetTimer_Update(&c->stepTimer);
        if (NetTimer_Expired(&c->stepTimer)) {
            c->nameState = 4;
            return 3;
        }
        return 0;
    case 1:
        return 1;
    default:
        return 3;
    }
}

/* 0x00317c10 (324 B) the server connected again with the session */
void MGCLNetworkConnection_Reconnect(MGCLNetworkConnection *self)
{
    struct {
        NetSession session;             /* +0x00 */
        void (*done)(s32);              /* +0x9c */
        u8   pada0[0xc];
    } req;
    u8 out[4];

    MgclLib_003b0708();
    req.session = self->base.session;
    req.done = NetCallback_MgclConnected;
    if (MgclLib_003b0548(&req, out) != 0)
        self->base.connectState = 0xb;
    else
        self->base.connectState = 2;
}

/* 0x00317d60 (204 B) the login asked (30 s) */
s32 MGCLNetworkConnection_LoginStateStep(MGCLNetworkConnection *self)
{
    QuadzillaNetworkConnection *c = &self->base;
    char req[0x50];

    switch (c->loginState) {
    case 0:
        c->loginState = 3;
        NetTimer_Start(&c->stepTimer, 30.0f);
        snprintf(req, 0x15, "1");
        if (MgclLib_003b01c0(req, NetCallback_MgclLogin) != 0)
            c->loginState = 4;
        return 0;
    case 3:
        Network_Update(0);
        NetTimer_Update(&c->stepTimer);
        if (NetTimer_Expired(&c->stepTimer)) {
            c->loginState = 4;
            return 3;
        }
        return 0;
    case 1:
        return 1;
    default:
        return 3;
    }
}

/* 0x00317e30 (572 B) the game made as name (two players over a modem,
   else four) and waited for; its world told to Medius. 1 done */
int MGCLNetworkConnection_MakeGame(MGCLNetworkConnection *self, const char *name)
{
    struct {
        char id[0x15];                  /* +0x000 */
        char name[0x40];                /* +0x015 */
        char text[0x100];               /* +0x055 */
        char password[0x20];            /* +0x155 */
        u8   pad175[3];
        s32  appId;                     /* +0x178 */
        s32  players;                   /* +0x17c */
        s32  a;                         /* +0x180 1 */
        s32  b;                         /* +0x184 1 */
        s32  c;                         /* +0x188 1 */
        s32  channel;                   /* +0x18c */
        s32  lobby;                     /* +0x190 */
        s32  d;                         /* +0x194 0 */
        s32  e;                         /* +0x198 */
        s32  f;                         /* +0x19c 2 */
        u8   pad1a0[0x30];
        s32  g;                         /* +0x1d0 1 */
    } req;

    self->joinState = 4;
    snprintf(req.id, 0x15, "1");
    snprintf(req.name, 0x40, name);
    snprintf(req.text, 0x100, "");
    snprintf(req.password, 0x20, "");
    req.appId = APP_ID;
    req.a = 1;
    req.b = 1;
    req.c = 1;
    REQ_SET_WORD(req.channel, MEDIUS()->kind);
    req.lobby = self->lobbyId;
    req.d = 0;
    if (NET()->link == PSXNET_DEVICE_MODEM) {
        req.e = 2;
        req.players = 2;
    } else {
        req.e = 1;
        req.players = 4;
    }
    REQ_SET_WORD(req.f, 2);
    req.g = 1;
    if (MgclLib_003b1b48(&req, NetCallback_MgclJoin) != 0)
        return 0;
    NetTimer_Start(&self->base.stepTimer, 30.0f);
    do {
    } while ((self->joinResult = (u8)MGCLNetworkConnection_MakeStep(self)) == 0);
    if (self->joinResult != 1)
        return 0;
    snprintf(self->hostName, 0x11, self->base.session.sessionKey);
    self->gameId = self->base.world;
    self->players = 1;
    snprintf(self->gameName, 0x40, "%s_%d", name, self->base.world);
    snprintf(self->gameText, 0x100, "");
    self->field_320 = 1;
    self->field_328 = 1;
    self->field_32c = 1;
    self->channel = MEDIUS()->kind;
    self->lobby = self->lobbyId;
    self->full = -1;
    self->open = 2;
    MediusLib_003ae628(self->hostName);
    MEDIUS()->lobby = self->lobbyId;
    if (NET()->link == PSXNET_DEVICE_MODEM) {
        self->maxPlayers = 2;
        self->field_33c = 2;
    } else {
        self->maxPlayers = 4;
        self->field_33c = 1;
    }
    return 1;
}

/* 0x00318070 (216 B) the game's creation waited for (30 s) */
s32 MGCLNetworkConnection_MakeStep(MGCLNetworkConnection *self)
{
    switch (self->joinState) {
    case 0:
        return 0;
    case 4:
        Network_Update(0);
        NetTimer_Update(&self->base.stepTimer);
        if (NetTimer_Expired(&self->base.stepTimer)) {
            self->joinState = 0xb;
            return 3;
        }
        return 0;
    case 5:
        return 1;
    case 8:
        return 3;
    case 9:
        return 3;
    case 0xa:
        return 3;
    case 0xb:
        return 3;
    default:
        return 3;
    }
}

/* 0x00318150 (164 B) the hosted game ended and waited for; then the
   Medius game left. 1 done */
int MGCLConnection_CloseGame(GameObject *obj)
{
    MGCLNetworkConnection *self = (MGCLNetworkConnection *)obj;
    struct {
        char id[0x18];                  /* +0x00 "1" */
        s32  world;                     /* +0x18 */
    } req;
    s32 r;

    memset(&req, 0, 0x1c);
    req.id[0] = '1';
    req.world = self->base.world;
    self->base.endState = 1;
    MgclLib_003b1c58(&req, NetCallback_MgclEnded);
    do {
        r = MGCLNetworkConnection_EndStep(self);
    } while (r == 0);
    SETTINGS()->local.host = 0;
    if (!(r == 1))
        return 0;
    return MediusConnection_LeaveGame(g_mediusConnection);
}

/* 0x00318200 (432 B) this console hosting: the library's session (the
   connections' callbacks), the game made, the session started, the
   heartbeat. 1 done */
int MGCLNetworkConnection_Host(MGCLNetworkConnection *self, const char *name)
{
    struct {
        u8   head[4];                   /* +0x00 */
        void (*joined)(s32, s32, s32, s32); /* +0x04 */
        void (*peerJoined)(s32, s32, const char *); /* +0x08 */
        void (*peerLeft)(s32, s32);     /* +0x0c */
        s32  players;                   /* +0x10 */
    } params;
    s32 out[3];

    NetLib_0039a968(&params);
    if (NET()->link == PSXNET_DEVICE_MODEM)
        params.players = 2;
    else
        params.players = 4;
    params.joined = QuadzillaNetwork_OnConnected;
    params.peerJoined = QuadzillaNetwork_OnPeerJoined;
    params.peerLeft = QuadzillaNetwork_OnPeerLeft;
    if (NetLib_0039a9c0(&params, out) == 0) {
        PSXNetwork_SetMode(NET(), 1);
        SETTINGS()->local.host = 1;
        SETTINGS()->local.addrA = out[2];
        SETTINGS()->local.id = 0;
        SBIT_OF(self->base.flags, 0, 1) = 1;
        SBIT_OF(self->base.flags, 0, 0) = 1;
        self->field_1ba = 1;
        self->players16 = 1;
        MgclLib_003b1688(self->gameInfo);
        Network_Update(0);
        Network_Update(0);
        Network_Update(1);
        if (!MGCLNetworkConnection_MakeGame(self, name))
            return 0;
        if (!(!GO_CALL(self, NC_SLOT_START_SESSION, int (*)(MGCLNetworkConnection *))(self))) {
            GO_CALL(self, NC_SLOT_HEARTBEAT, void (*)(MGCLNetworkConnection *, s32))(self, 1);
            NetTimer_Start(&self->base.heartbeat, 10.0f);
            MEDIUS()->inSession = 1;
            return 1;
        }
        return 0;
    }
    return 0;
}

/* 0x003183b0 (108 B) the game's world removed from Medius */
void MGCLNetworkConnection_EndGame(GameObject *obj)
{
    MGCLNetworkConnection *self = (MGCLNetworkConnection *)obj;
    struct {
        char sessionKey[0x14];          /* +0x00 */
        s32  world;                     /* +0x14 */
        char name[0x40];                /* +0x18 */
        char text[0x20];                /* +0x58 */
        s32  a;                         /* +0x78 0 */
    } req;

    snprintf(req.sessionKey, 0x11, self->base.session.sessionKey);
    req.world = self->base.world;
    snprintf(req.name, 0x40, "");
    snprintf(req.text, 0x20, "");
    req.a = 0;
    MediusLib_003ae6c0(&req);
}

/* 0x00318420 (148 B) the game's end waited for (the peer's value lost:
   failed) */
s32 MGCLNetworkConnection_EndStep(MGCLNetworkConnection *self)
{
    switch (self->base.endState) {
    case 1:
        QuadzillaNetwork_Poll(QNET());
        if (!(!QuadzillaNetwork_PeerValue(QNET(), self->base.handle))) {
            self->base.endState = 3;
            return 3;
        }
        return 0;
    case 2:
        return 1;
    case 3:
    default:
        return 3;
    }
}

/* 0x003184c0 (212 B) the session id's request stepped: the game's id
   set from it, the network pumped once it came */
s32 MGCLNetworkConnection_JoinStep(MGCLNetworkConnection *self)
{
    QuadzillaNetworkConnection *c = &self->base;

    switch (c->joinStep) {
    case 2:
        if (self->sessionId != -1) {
            Network_Update(1);
            c->joinStep = 3;
        }
        break;
    case 1:
        c->joinSub = (u8)MGCLNetworkConnection_SessionStep(self);
        switch (c->joinSub) {
        case 1:
            break;
        case 2:
            self->gameId = self->sessionId;
            Network_Update(1);
            c->joinStep = 3;
            c->joinSub = 0;
            break;
        case 3:
            c->joinSub = 0;
            break;
        }
        break;
    case 3:
        c->joinSub = 0;
        break;
    }
    return c->joinStep;
}

/* 0x003185a0 (152 B) this console's session id asked */
s32 MGCLNetworkConnection_SessionStep(MGCLNetworkConnection *self)
{
    struct {
        char id[0x18];                  /* +0x00 */
        s32  addr;                      /* +0x18 */
        s32  a;                         /* +0x1c 0 */
        char pad[0x30];
    } req;

    switch (self->base.joinSub) {
    case 0:
        self->base.joinSub = 1;
        snprintf(req.id, 0x15, "1");
        req.addr = SETTINGS()->local.addrA;
        req.a = 0;
        MgclLib_003b1d78(&req, NetCallback_MgclStatus);
        return 1;
    case 1:
        Network_Update(0);
        return 1;
    case 2:
        return 2;
    default:
        return 3;
    }
}

/* 0x00318640 (356 B) vtable slot 35: logged in, every 10 s (or forced)
   the hosted game's players (the room left) told Medius and MGCL */
void MGCLNetworkConnection_Heartbeat(MGCLNetworkConnection *self, s32 force)
{
    s32 ms;

    if (!(self->base.status != NCS_DONE)) {
        NetTimer_Update(&self->base.heartbeat);
        if (!NetTimer_Expired(&self->base.heartbeat) && force == 0)
            return;
        if (self->joinResult == 1 && SETTINGS()->local.host != 0) {
            self->players = QuadzillaSettings_PeerCount(SETTINGS()) + 1;
            if (NET()->link == PSXNET_DEVICE_MODEM) {
                if (!(self->players < 2) || self->open == 3)
                    self->full = 1;
                else
                    self->full = 0;
            } else {
                if (!(self->players < 4) || self->open == 3)
                    self->full = 1;
                else
                    self->full = 0;
            }
            MediusLib_003ae628(self->hostName);
            NetLib_0039e748();
            Net_GetTime(&ms);
            self->players16 = (u16)(QuadzillaSettings_PeerCount(SETTINGS()) + 1);
        } else {
            self->players16 = 0;
        }
        MgclLib_003b1688(self->gameInfo);
        NetLib_0039e748();
        Net_GetTime(&ms);
        NetTimer_Start(&self->base.heartbeat, 10.0f);
    }
}

/* 0x003187b0 (192 B) vtable slot 34: the asked login stepped */
void MGCLNetworkConnection_Update(MGCLNetworkConnection *self)
{
    QuadzillaNetworkConnection *c = &self->base;
    s32 r;

    switch (c->action) {
    case 0:
        break;
    case 1:
        c->action = 2;
        break;
    case 2:
        switch ((u8)MGCLNetworkConnection_LoginStep(self, 0)) {
        case 0:
            break;
        case 1:
            c->action = NCA_NONE;
            break;
        case 4:
            c->action = NCA_NONE;
            break;
        case 2:
        case 3:
        default:
            c->loginStep = 10;
            break;
        }
        break;
    case 6:
    case 10:
        break;
    }
}

/* ============================================ LanNetworkConnection */

/* a host's address as the listener hands it: its text and port, in words
   (copied whole, word by word) */
typedef struct LanHostAddr {
    s32         addr[4];            /* +0x00 the text */
    s32         port;               /* +0x10 */
} LanHostAddr;

/* 0x00318870 (104 B) a game made from a host's address (its text, its
   port); not asked yet */
LanGame *LanGame_FromAddress(LanGame *out, const s32 *addr)
{
    LanHostAddr a = *(const LanHostAddr *)addr;

    strcpy(out->addr, (const char *)a.addr);
    out->field_10 = a.port;
    out->answered = 0;
    out->queried = 0;
    return out;
}

/* 0x003188e0 (68 B) the same host: the port and the address's text */
int LanGame_SameHost(const LanGame *a, const LanGame *b)
{
    return b->field_10 == a->field_10 && strcmp(b->addr, a->addr) == 0;
}

/* 0x00318930 (152 B) no session */
GameObject *LanNetworkConnection_ctor(GameObject *volatile obj)
{

    GameObject_ctor(&((LanNetworkConnection *)obj)->base, 1);
    ((LanNetworkConnection *)obj)->base.vptr = LAN_VTABLE;
    ContainerList_Listener_ctor(&((LanNetworkConnection *)obj)->listeners);
    ContainerList_Query_ctor(&((LanNetworkConnection *)obj)->queries);
    NetTimer_ctor(&((LanNetworkConnection *)obj)->timer);
    ((LanNetworkConnection *)obj)->handle = -1;
    ContainerList_Listener_Init(&((LanNetworkConnection *)obj)->listeners, 5, 0x10);
    ContainerList_Query_Init(&((LanNetworkConnection *)obj)->queries, 5, 0x10);
    ((LanNetworkConnection *)obj)->dropped = 0;
    return obj;
}

/* 0x003189d0 (136 B) */
LanNetworkConnection *LanNetworkConnection_dtor(LanNetworkConnection *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = LAN_VTABLE;
        if (&self->queries != NULL)
            Mem_FreeUntagged(self->queries.items);
        if (&self->listeners != NULL)
            Mem_FreeUntagged(self->listeners.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00318a60 (844 B) a LAN game hosted (join NULL) or joined (the host's
   address); its connection waited for (15 s); this console's handle, the
   session started, its name the profile's. 1 done */
int LanConnection_Open(LanNetworkConnection *self, const void *join)
{
    s32 r;
    QuadzillaSettings *s;
    struct {
        u8   head[4];                   /* +0x00 */
        void (*joined)(s32, s32, s32, s32); /* +0x04 */
        void (*peerJoined)(s32, s32, const char *); /* +0x08 */
        void (*peerLeft)(s32, s32);     /* +0x0c */
        s32  players;                   /* +0x10 */
    } host;
    NetSession addr;
    struct {
        u8   head[4];                   /* +0x00 */
        s32  type;                      /* +0x04 4 */
        NetSession session;             /* +0x08 the host's address in its first words */
        void (*joined)(s32, s32, s32, s32); /* +0xa4 */
        void (*left)(s32, s32, s32, s32); /* +0xa8 */
        void (*peerJoined)(s32, s32, const char *); /* +0xac */
        void (*peerLeft)(s32, s32);     /* +0xb0 */
    } params;
    s32 hostOut[3];
    s32 out[3];
    s32 state;
    void *profile;

    if (join == NULL) {
        NetLib_0039a968(&host);
        host.joined = QuadzillaNetwork_OnConnected;
        host.peerJoined = QuadzillaNetwork_OnPeerJoined;
        host.peerLeft = QuadzillaNetwork_OnPeerLeft;
        host.players = 4;
        if (NetLib_0039a9c0(&host, hostOut) == 0) {
            self->handle = hostOut[2];
            SETTINGS()->local.host = 1;
        } else {
            self->handle = -1;
            return 0;
        }
    } else {
        addr.type = 2;
        REQ_SET_WORD(addr.addresses[0].type, 2);
        strncpy(addr.addresses[0].address, (const char *)join, 0x10);
        addr.addresses[0].port = ((const LanGame *)join)->field_10;
        addr.addresses[1].type = 0;
        NetLib_0039a040(&params);
        params.session = addr;
        params.joined = QuadzillaNetwork_OnConnected;
        params.left = QuadzillaNetwork_OnDisconnected;
        params.peerJoined = QuadzillaNetwork_OnPeerJoined;
        params.peerLeft = QuadzillaNetwork_OnPeerLeft;
        params.type = 4;
        if (NetLib_0039a0a0(&params, out) == 0) {
            self->handle = out[2];
        } else {
            self->handle = -1;
            return 0;
        }
    }
    NetTimer_Start(&self->timer, 15.0f);
    do {
        if (NetLib_0039e778() != 0)
            return 0;
        if ((r = NetLib_003974a0(&state, self->handle)) != 0)
            return 0;
        NetTimer_Update(&self->timer);
    } while (!NetTimer_Expired(&self->timer) && state == 2);
    if (state != 1)
        return 0;
    if (r != 0)
        return 0;
    SETTINGS()->local.addrA = self->handle;
    if (!LanNetworkConnection_StartSession(self)) {
        NetLib_0039ea30(SETTINGS()->local.addrA);
        return 0;
    }
    s = SETTINGS();
    profile = (&s->memoryCard)[s->profileSlot];
    strcpy(s->local.tag, (const char *)profile);
    s = SETTINGS();
    profile = (&s->memoryCard)[s->profileSlot];
    s->local.racerNumber = ((const QuadzillaUIProfile *)profile)->racerNumber;
    return 1;
}

/* 0x00318db0 (156 B) the library's session on this console's handle
   (as the connections' StartSession, without the peers' sizes) */
int LanNetworkConnection_StartSession(LanNetworkConnection *self)
{
    if (NetLib_0039b420(SETTINGS()->local.addrA, "MyClientName", 1, 1, (SETTINGS()->local.host == 1) ? 1 : 0, 0, NetCallback_PeerJoined,
                        NetCallback_PeerLeft) != 0)
        return 0;
    NetLib_003969a0(&SETTINGS()->local.addrB, SETTINGS()->local.addrA);
    NetLib_00396aa0(NetCallback_HostChanged);
    return 1;
}

/* 0x00318e50 (156 B) the LAN game ended: the session left and closed,
   the settings' network reset. 1 done */
int LanNetworkConnection_EndGame(GameObject *self)
{
    if (NetLib_0039b840(SETTINGS()->local.addrA) != 0)
        return 0;
    if (NetLib_0039ea30(SETTINGS()->local.addrA) != 0)
        return 0;
    SETTINGS()->local.addrA = -1;
    SETTINGS()->local.used = 0;
    QuadzillaSettings_ResetNetwork(SETTINGS());
    SETTINGS()->network = 1;
    return 1;
}

/* 0x00318ef0 (64 B) vtable slot 12: the network pumped */
int LanNetworkConnection_Tick(LanNetworkConnection *self, float dt)
{
    Network_Update(0);
    return GameObject_Tick(&self->base, dt);
}

/* 0x00318f30 (8 B) */
int LanConnection_AddListener(GameObject *self, void *listener)
{
    return ContainerList_Listener_AddUnique(&((LanNetworkConnection *)self)->listeners, listener);
}

/* 0x00318f40 (8 B) */
int LanConnection_RemoveListener(GameObject *self, void *listener)
{
    return ContainerList_Listener_Remove(&((LanNetworkConnection *)self)->listeners, listener);
}

/* 0x00318f50 (140 B) each listener told of a game's host (slot 0) */
void LanNetworkConnection_GameFound(LanNetworkConnection *self, const LanAddr *addr)
{
    LanAddr a = *addr;
    void **l;
    s32 i;

    for (i = 0; i < self->listeners.count; i++) {
        l = (void **)ContainerList_Listener_Get(&self->listeners, i);
        VIRTUAL_CALL_AT(0, 8, void (*)(void *, LanAddr *))(l, &a);
    }
}

/* 0x00318fe0 (112 B) each listener told a game's info (slot 1) */
void LanNetworkConnection_GameInfo(LanNetworkConnection *self, const void *info)
{
    void **l;
    s32 i;

    for (i = 0; i < self->listeners.count; i++) {
        l = (void **)ContainerList_Listener_Get(&self->listeners, i);
        VIRTUAL_CALL_AT(0, 0xc, void (*)(void *, const void *))(l, info);
    }
}

/* 0x00319050 (68 B) the broadcast's answer: a host found */
void LanNetworkConnection_OnSearchReply(const char *addr, s32 port)
{
    LanAddr a;

    strcpy(a.addr, addr);
    a.port = port;
    LanNetworkConnection_GameFound(LAN(), &a);
}

/* 0x003190a0 (12 B) the LAN searched */
void LanConnection_Search(GameObject *self)
{
    NetLib_00399928(LanNetworkConnection_OnSearchReply);
}

/* 0x003190b0 (276 B) each host that asked answered with this game's
   info (this console's name, the session's players, an event running,
   the profile's name, the kind); the queries cleared */
void LanConnection_Poll(GameObject *obj)
{
    s32 i;
    LanNetworkConnection *self = (LanNetworkConnection *)obj;
    u8 query[0x10];
    LanGameInfo info;
    char local[0x10];
    u8 entry[0x10];
    u8 to[4];
    s32 players;
    typedef struct { u8 b[0x10]; } Bytes16;

    for (i = 0; i < self->queries.count; i++) {
        ContainerList_Query_Get(entry, &self->queries, i);
        *(Bytes16 *)query = *(Bytes16 *)entry;
        LanSock_AddrOf(to, (const LanGame *)query);
        LanSock_LocalName(local);
        NetLib_00397508(&players, self->handle);
        strcpy(info.addr, local);
        info.closed = GAME()->event != NULL;
        info.players = players;
        strcpy(info.name, SETTINGS()->local.tag);
        info.kind = LAN()->kind;
        LanSock_Send(0, to, 2, g_lanInfoMsg, 0x5c, &info);
    }
    ContainerList_Query_Clear(&self->queries);
}

/* 0x003191d0 (72 B) a host's query kept for the next Poll */
void LanNetworkConnection_AddQuery(LanNetworkConnection *self, const u8 *addr)
{
    typedef struct { u8 b[0x10]; } Addr16;
    Addr16 a = *(const Addr16 *)addr;

    ContainerList_Query_Add(&self->queries, a.b);
}

/* 0x00319220 (8 B) no queries */
void LanConnection_Start(GameObject *self)
{
    ContainerList_Query_Clear(&((LanNetworkConnection *)self)->queries);
}

/* 0x00319230 (48 B) the query message: kept. Its size */
s32 LanNetworkConnection_OnQuery(s32 a0, s32 a1, s32 a2, const void *data)
{
    if (g_lanConnection != NULL)
        LanNetworkConnection_AddQuery(LAN(), (const u8 *)data);
    return 0x10;
}

/* 0x00319260 (40 B) the info message: the listeners told. Its size */
s32 LanNetworkConnection_OnInfo(s32 a0, s32 a1, s32 a2, const void *data)
{
    LanNetworkConnection_GameInfo(LAN(), data);
    return 0x5c;
}

/* ======================= ContainerList.h / ContainerQueue.h copies */

/* 0x00319290 (20 B) */
ContainerQueue *ContainerQueue_Item_ctor(ContainerQueue *self)
{
    self->head = NULL;
    self->tail = NULL;
    self->count = 0;
    return self;
}

/* 0x003192b0 (64 B) the nodes dropped */
void ContainerQueue_Item_Clear(ContainerQueue *self)
{
    while (self->count != 0)
        ContainerQueue_Item_Pop(self);
}

/* 0x003192f0 (48 B) */
ContainerList *ContainerList_Query_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00319320 (124 B) room for capacity 16-byte items */
int ContainerList_Query_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 4, "ContainerList.h", 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* a query entry: 16 bytes, copied a byte pair at a time (byte-aligned) */
typedef struct QueryBytes {
    u8 b[0x10];
} QueryBytes;

/* 0x003193a0 (56 B) item i copied out */
void ContainerList_Query_Get(u8 *out, ContainerList *self, s32 i)
{
    *(QueryBytes *)out = ((QueryBytes *)self->items)[i];
}

/* 0x003193e0 (56 B) */
void ContainerList_Query_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 4);
    self->count = 0;
}

/* 0x00319420 (48 B) */
ContainerList *ContainerList_Listener_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00319450 (124 B) */
int ContainerList_Listener_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, "ContainerList.h", 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x003194d0 (196 B) item added unless there. Whether it was */
int ContainerList_Listener_AddUnique(ContainerList *self, void *item)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item)
            return 0;
    }
    if (!(self->count < self->capacity ||
        ContainerList_Listener_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x003195a0 (124 B) item removed (the last moved into its place) */
int ContainerList_Listener_Remove(ContainerList *self, void *item)
{
    s32 n = self->count;
    s32 i;

    if (self->count <= 0)
        return 0;
    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item) {
            self->items[i] = self->items[n - 1];
            self->count--;
            return 1;
        }
    }
    return 0;
}

/* 0x00319620 (20 B) */
void *ContainerList_Listener_Get(ContainerList *self, s32 i)
{
    return self->items[i];
}

/* 0x00319640 (48 B) */
ContainerList *ContainerList_NetGame_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00319670 (124 B) */
int ContainerList_NetGame_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, "ContainerList.h", 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x003196f0 (20 B) */
void ContainerList_NetGame_Sort(ContainerList *self, int (*compare)(const void *, const void *))
{
    qsort(self->items, self->count, 4, compare);
}

/* 0x00319710 (56 B) */
void ContainerList_NetGame_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* 0x00319750 (48 B) */
ContainerList *ContainerList_Peer_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00319780 (124 B) */
int ContainerList_Peer_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, "ContainerList.h", 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00319800 (196 B) a 16-byte item added (grown). Whether it was */
int ContainerList_Query_Add(ContainerList *self, const u8 *item)
{
    QueryBytes a = *(const QueryBytes *)item;

    if (!(self->count < self->capacity ||
        ContainerList_Query_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    ((QueryBytes *)self->items)[self->count] = a;
        self->count++;
        return 1;
}

/* 0x003198d0 (104 B) the head's value, its node freed */
void *ContainerQueue_Item_Pop(ContainerQueue *self)
{
    QueueNode *n = self->head;
    s32 value = n->value;

    if (n->next != NULL)
        self->head = n->next;
    self->head->prev = NULL;
    if (n != NULL && n != NULL)
        Mem_Delete(n);
    self->count--;
    return (void *)value;
}

/* 0x00319940 (140 B) item queued at the tail */
void ContainerQueue_Item_Push(ContainerQueue *self, void *item)
{
    QueueNode *n = (QueueNode *)Mem_New(0xc, "ContainerQueue.h", 0x39);

    if (n != NULL) {
        n->value = (s32)item;
        n->prev = NULL;
        n->next = NULL;
    }
    if (self->count == 0) {
        self->head = n;
        self->tail = n;
    } else {
        self->tail->next = n;
        n->prev = self->tail;
        self->tail = n;
    }
    self->count++;
}

/* 0x003199d0 (152 B) room for capacity 16-byte items (only grown) */
int ContainerList_Query_Grow(ContainerList *self, s32 capacity)
{
    void **items;
    void **old;

    if (capacity <= self->capacity)
        return 0;
    items = (void **)Mem_Alloc(capacity << 4, "ContainerList.h", 0x4d);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 4);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}

/* 0x00319a70 (152 B) room for capacity pointers (only grown) */
int ContainerList_Listener_Grow(ContainerList *self, s32 capacity)
{
    void **items;
    void **old;

    if (capacity <= self->capacity)
        return 0;
    items = (void **)Mem_Alloc(capacity << 2, "ContainerList.h", 0x4d);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043dc98 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043dcb0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043dcc0 */
static const void *LanNetworkConnection_typeinfo_bases[] = { /* 0x0043dcd0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *LanNetworkConnection_typeinfo[2] = { "LanNetworkConnection", LanNetworkConnection_typeinfo_bases }; /* 0x0043dce8 */
static const void *QuadzillaNetworkConnection_typeinfo_bases[] = { /* 0x0043dd30 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaNetworkConnection_typeinfo[2] = { "QuadzillaNetworkConnection", QuadzillaNetworkConnection_typeinfo_bases }; /* 0x0043dd48 */
static const void *MGCLNetworkConnection_typeinfo_bases[] = { /* 0x0043dd50 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaNetworkConnection_typeinfo, 0, 0, 0,
};
static const void *MGCLNetworkConnection_typeinfo[2] = { "MGCLNetworkConnection", MGCLNetworkConnection_typeinfo_bases }; /* 0x0043dd70 */
static const void *MediusNetworkConnection_typeinfo_bases[] = { /* 0x0043dda0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaNetworkConnection_typeinfo, 0, 0, 0,
};
static const void *MediusNetworkConnection_typeinfo[2] = { "MediusNetworkConnection", MediusNetworkConnection_typeinfo_bases }; /* 0x0043ddc0 */
static const void *QuadzillaUINetworkManager_typeinfo_bases[] = { /* 0x0043ddf0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUINetworkManager_typeinfo[2] = { "QuadzillaUINetworkManager", QuadzillaUINetworkManager_typeinfo_bases }; /* 0x0043de08 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *LanNetworkConnection_vtable[] = {       /* 0x0045fc90 */
    (void *)LanNetworkConnection_typeinfo, 0, (void *)LanNetworkConnection_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)LanNetworkConnection_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *MGCLNetworkConnection_vtable[] = {      /* 0x0045fd10 */
    (void *)MGCLNetworkConnection_typeinfo, 0, (void *)MGCLNetworkConnection_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)MGCLNetworkConnection_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaNetworkConnection_Reset,
    (void *)QuadzillaNetworkConnection_Login, (void *)QuadzillaNetworkConnection_Create,
    (void *)QuadzillaNetworkConnection_Slot30, (void *)QuadzillaNetworkConnection_Refresh,
    (void *)QuadzillaNetworkConnection_StartSession, (void *)QuadzillaNetworkConnection_ClearList,
    (void *)MGCLNetworkConnection_Update, (void *)MGCLNetworkConnection_Heartbeat,
    (void *)QuadzillaNetworkConnection_ReadConfig,
};
void *MediusNetworkConnection_vtable[] = {    /* 0x0045fdb0 */
    (void *)MediusNetworkConnection_typeinfo, 0, (void *)MediusNetworkConnection_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)MediusNetworkConnection_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaNetworkConnection_Reset,
    (void *)QuadzillaNetworkConnection_Login, (void *)QuadzillaNetworkConnection_Create,
    (void *)QuadzillaNetworkConnection_Slot30, (void *)QuadzillaNetworkConnection_Refresh,
    (void *)QuadzillaNetworkConnection_StartSession, (void *)QuadzillaNetworkConnection_ClearList,
    (void *)MediusNetworkConnection_Update, (void *)MediusNetworkConnection_Heartbeat,
    (void *)QuadzillaNetworkConnection_ReadConfig,
};
void *QuadzillaNetworkConnection_vtable[] = { /* 0x0045fe50 */
    (void *)QuadzillaNetworkConnection_typeinfo, 0, (void *)QuadzillaNetworkConnection_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaNetworkConnection_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaNetworkConnection_Reset,
    (void *)QuadzillaNetworkConnection_Login, (void *)QuadzillaNetworkConnection_Create,
    (void *)QuadzillaNetworkConnection_Slot30, (void *)QuadzillaNetworkConnection_Refresh,
    (void *)QuadzillaNetworkConnection_StartSession, (void *)QuadzillaNetworkConnection_ClearList, 0, 0,
    (void *)QuadzillaNetworkConnection_ReadConfig,
};
void *QuadzillaUINetworkManager_vtable[] = {  /* 0x0045fef0 */
    (void *)QuadzillaUINetworkManager_typeinfo, 0, (void *)QuadzillaUINetworkManager_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)QuadzillaUINetworkManager_Initialize, (void *)GameObject_TickInactive,
    (void *)QuadzillaUINetworkManager_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
