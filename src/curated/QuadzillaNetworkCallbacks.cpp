/* QuadzillaNetworkCallbacks.cpp - curated reconstruction of TU
 * "QuadzillaNetworkCallbacks.cpp" (0x309840-0x30a9bf, its name at 0x43d370):
 * the callbacks the network libraries answer through - a LAN message
 * queued for the UI, the peers joining, leaving and hosting, the Medius
 * and MGCL connections' steps (connected, logged in, their names, the game
 * list, the chat), the lobby page's and the legal page's requests - and
 * ContainerList's Add and Grow for the game list's entries.
 *
 * A callback gets the library's reply in its fourth argument (r); its
 * status at +0x18 (0 success; the Medius errors negative). The connection
 * objects (g_mediusConnection, g_mgclConnection, g_lanConnection; the
 * network TU at 0x3140a0, not yet curated) are written by their offsets.
 * QuadzillaNetwork.cpp ends before it; SignatureWave.cpp follows.
 *
 * Checked against the disassembly (0x309d20-0x309d60, 0x30a370, 0x30a5a0
 * and 0x30a860 had no decompilation).
 */
#include "curated/quadzilla_network.h"
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_overlay_manager.h" /* the info text */
#include "curated/quadzilla_overlays.h" /* QuadzillaInfoText_Show */
#include "curated/quadzilla_ui_pages.h" /* QuadzillaUIOnlineLegal_*, the lobby page,
                                           ContainerList_Ptr_Add */
#include "curated/psx_render.h"         /* Mem_*, memcpy, memset, snprintf, strcmp,
                                           strlen, strncpy */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7ca0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7cb0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004b7cc0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004b7cd0 (not used) */

extern GameObject *g_networkUI;                 /* 0x004b7e60 the QuadzillaUINetworkManager */
extern GameObject *g_lanConnection;             /* 0x004b7e78 */
extern int   Net_GetTime(s32 *ms);                                              /* 0x00397410 */
extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern void  NetLib_00396d30(char *out, s32 addrA, s32 addrB);                  /* 0x00396d30 the
                                                                                   address as text */
extern s32   MgclLib_003b19e8(void *reply);                                     /* 0x003b19e8 */
/* the network TU's (0x3140a0-, not yet curated) */
extern void  MediusChat_Receive(void *list, const u8 *r, const u8 *data);     /* 0x003154c0 */
extern void  MediusChat_Queue(void *list, void *item);                       /* 0x00315640 */
extern void  MediusNetworkConnection_BackPage(GameObject *self);                      /* 0x003168c0 */

static const char kFile[] = "QuadzillaNetworkCallbacks.cpp";
static const char kListFile[] = "ContainerList.h";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define EVENT()                 ((QuadzillaEvent *)GAME()->event)
#define OVERLAYS()              ((QuadzillaOverlayManager *)EVENT()->overlays)
#define QNET()                  ((QuadzillaNetwork *)GAME()->network)
#define UI_PAGE()               (*(void **)(*(u8 **)((u8 *)GAME()->uiManager + 0x30) + 0x14c))
#define R_S32(r, off)           (*(const s32 *)((r) + (off)))
#define R_S8(r, off)            (*(const s8 *)((r) + (off)))
#define R_STATUS(r)             R_S32(r, 0x18)
/* the connections' (both a NetworkConnection) */
#define CONN_U8(c, off)         (*(u8 *)((u8 *)(c) + (off)))
#define CONN_U16(c, off)        (*(u16 *)((u8 *)(c) + (off)))
#define CONN_S32(c, off)        (*(s32 *)((u8 *)(c) + (off)))
#define CONN_PTR(c, off)        (*(void **)((u8 *)(c) + (off)))
#define CONN_SESSION            0x50    /* 0x9c B, the login's */
#define CONN_NAME               0xc8    /* 0x11 B, the account's */
#define CONN_RESULT             0xec
#define CONN_USER               0xf0    /* 0x10 B */
#define CONN_USER_ID            0x100
#define CONN_LOGOFF_STATE       0x122
#define CONN_CONNECT_STATE      0x123
#define CONN_ACCOUNT_STATE      0x124
#define CONN_NAME_STATE         0x126
#define CONN_LOGIN_STATE        0x127
#define CONN_LIST_STATE         0x12d
#define CONN_HOSTING            0x12f
#define CONN_END_STATE          0x132
#define CONN_HANDLE             0x13c
#define CONN_GAMES              0x144   /* ContainerList * of NetGameEntry */
#define CONN_JOIN_STATE         0x1a3
#define CONN_PEERS16            0x1bc
#define CONN_PEERS              0x1dc
#define CONN_LAST_STATUS        0x2c0
#define CONN_LOGIN_STATUS       0x2c4
#define CONN_MAX_PEERS          0x324
#define CONN_OPEN               0x340   /* 2: taking players */
#define CONN_SESSION_ID         0x348
#define CONN_JOINED_ID          0x46c
#define CONN_CHAT               0x478
#define LAN_HOST_LOST           0x78
#define MEDIUS_FAIL_A           -0x3d8
#define NET_MESSAGE_SIZE        0x2c

/* a game of the Medius list (0x4c B) */
typedef struct NetGameEntry {
    s32         id;                 /* +0x00 */
    char        name[0x40];         /* +0x04 */
    s32         players;            /* +0x44 */
    s32         maxPlayers;         /* +0x48 */
} NetGameEntry;

int ContainerList_GameEntry_Add(ContainerList *self, NetGameEntry *item);
int ContainerList_GameEntry_Grow(ContainerList *self, s32 capacity);

/* 0x00309840 (172 B) the LAN library's message (0x2c B; from a0, a1, a2)
   queued for the network UI. Its size (0: no UI) */
s32 NetCallback_QueueMessage(s32 a0, s32 a1, s32 a2, const void *data)
{
    u8 *msg;

    if (g_networkUI != NULL) {
        msg = (u8 *)Mem_New(NET_MESSAGE_SIZE, kFile, 494);
        memcpy(msg, data, NET_MESSAGE_SIZE);
        *(s32 *)(msg + 0xc) = a2;
        *(s32 *)(msg + 8) = a0;
        *(s32 *)(msg + 0x10) = a1;
        ContainerList_Ptr_Add((ContainerList *)((u8 *)g_networkUI + 0x38), msg);
        return NET_MESSAGE_SIZE;
    }
    return 0;
}

/* 0x003098f0 (204 B) a peer's ping (by its address's text, name) kept */
void NetCallback_PeerPing(s32 status, const char *name, s32 value)
{
    char addr[16];
    s32 i;
    s32 found;

    if (status == 0) {
        found = 0;
        for (i = 0; i < 3; i++) {
            if (SETTINGS()->peers[i].used != 0) {
                NetLib_00396d30(addr, SETTINGS()->peers[i].addrA, SETTINGS()->peers[i].addrB);
                if (strcmp(name, addr) == 0) {
                    found = 1;
                    break;
                }
            }
        }
        if (found)
            SETTINGS()->peers[i].ping = value;
    }
}

/* 0x003099c0 (28 B) a peer joined: counted */
void NetCallback_PeerJoined(void)
{
    SETTINGS()->field_7d4++;
}

/* 0x003099e0 (304 B) a peer left: uncounted, removed ("Player %s has left
   the game." during a session), the MGCL connection's counts updated (as
   QuadzillaNetwork_OnPeerLeft) */
void NetCallback_PeerLeft(s32 addrA, s32 addrB)
{
    char msg[0x40];
    char tag[0x10];
    GameObject *info;

    SETTINGS()->field_7d4--;
    if (QuadzillaSettings_RemovePeer(SETTINGS(), addrA, addrB, tag) != 0 && addrB != 0 &&
        tag[0] != '\0' && QNET()->active != 0 && GAME()->event != NULL) {
        snprintf(msg, sizeof(msg), "Player %s has left the game.", tag);
        info = (GameObject *)OVERLAYS()->infoText;
        if (info != NULL)
            QuadzillaInfoText_Show(info, 4.0f, msg, 0, 0, -1.0f, -1);
    }
    if (g_mgclConnection != NULL) {
        CONN_U16(g_mgclConnection, CONN_PEERS16) = (u16)QuadzillaSettings_PeerCount(SETTINGS());
        CONN_S32(g_mgclConnection, CONN_PEERS) = QuadzillaSettings_PeerCount(SETTINGS());
    }
}

/* 0x00309b10 (232 B) the host changed to (addrA, addrB): marked (this
   console, a peer, or the LAN connection told it is gone), the peers
   sorted; the MGCL connection told whether this console hosts */
void NetCallback_HostChanged(s32 addrA, s32 addrB)
{
    QuadzillaSettings *s;
    NetPeer *peer;

    if (g_networkUI != NULL) {
        if (g_lanConnection != NULL) {
            s = SETTINGS();
            if (addrB == s->local.addrB) {
                s->local.host = 1;
            } else {
                peer = QuadzillaSettings_FindPeer(s, addrA, addrB);
                if (!(peer == NULL))
            peer->host = 1;
        else
            CONN_S32(g_lanConnection, LAN_HOST_LOST) = 1;
            }
            QuadzillaSettings_SortPeers(SETTINGS());
        }
        if (g_mgclConnection != NULL) {
            CONN_S32(g_mgclConnection, CONN_SESSION_ID) = -1;
            if (addrB == SETTINGS()->local.addrB)
                CONN_U8(g_mgclConnection, CONN_HOSTING) = 1;
            else
                CONN_U8(g_mgclConnection, CONN_HOSTING) = 2;
        }
    }
}

/* 0x00309c00 (100 B) a list event (kind 0, the settings' field_55c 2):
   passed to the Medius connection's list */
void NetCallback_ListEvent(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    switch (R_S32(r, 0x3c)) {
    case 0:
        if (SETTINGS()->field_55c == 2)
            MediusChat_Receive(CONN_PTR(g_mediusConnection, CONN_CHAT), r, r + 0x40);
        break;
    case 1:
        break;
    }
}

/* 0x00309c70 (176 B) a chat message (not the -0x3c7 error): its sender,
   this account and its text (0x70 B) added to the Medius connection's
   list */
void NetCallback_ChatMessage(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    u8 *msg;

    if (!(R_S32(r, 0x58) == -0x3c7)) {
        msg = (u8 *)Mem_New(0x70, kFile, 664);
        strncpy((char *)msg, (const char *)r, 0x15);
        strncpy((char *)msg + 0x15, (const char *)g_mediusConnection + CONN_NAME, 0x11);
        strncpy((char *)msg + 0x30, (const char *)r + 0x15, 0x40);
        msg[0x14] = 0;
        msg[0x25] = 0;
        msg[0x6f] = 0;
        *(s32 *)(msg + 0x28) = 0;
        *(s32 *)(msg + 0x2c) = -1;
        MediusChat_Queue(CONN_PTR(g_mediusConnection, CONN_CHAT), msg);
    }
}

/* 0x00309d20 (8 B) */
void NetCallback_None(void)
{
}

/* 0x00309d30 (8 B) */
void NetCallback_None2(void)
{
}

/* 0x00309d40 (32 B) the MGCL session's id (r +4) */
void NetCallback_MgclSession(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    s32 id = R_S32(r, 4);

    CONN_S32(g_mgclConnection, CONN_SESSION_ID) = id;
    CONN_S32(g_mgclConnection, CONN_RESULT) = id;
}

/* 0x00309d60 (96 B) Medius connected (handle; < 0 failed: state 11, else
   3 and a network game) */
void NetCallback_MediusConnected(s32 handle)
{
    if (handle >= 0) {
        SETTINGS()->network = 1;
        CONN_S32(g_mediusConnection, CONN_HANDLE) = handle;
        CONN_U8(g_mediusConnection, CONN_CONNECT_STATE) = 3;
    } else {
        CONN_S32(g_mediusConnection, CONN_HANDLE) = -1;
        CONN_U8(g_mediusConnection, CONN_CONNECT_STATE) = 0xb;
    }
}

/* 0x00309dc0 (120 B) the Medius account's name (r +0x1c; state 1, else 4) */
void NetCallback_MediusName(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    switch (R_STATUS(r)) {
    case 0:
        snprintf((char *)g_mediusConnection + CONN_NAME, 0x11, (const char *)r + 0x1c);
        CONN_U8(g_mediusConnection, CONN_NAME_STATE) = 1;
        break;
    case -1000:
        CONN_U8(g_mediusConnection, CONN_NAME_STATE) = 4;
        break;
    default:
        CONN_U8(g_mediusConnection, CONN_NAME_STATE) = 4;
        break;
    }
}

/* the connection as the login callback reads its user name (an array member:
   cast to a pointer it is indexed index first under the pragma) */
typedef struct MediusConnView { u8 pad_00[0xf0]; char user[0x10]; } MediusConnView;

/* the smaller of two ints (inlined: its first argument is the call) */
static inline s32 NetMin_(s32 a, s32 b) { return (a > b) ? b : a; }

/* 0x00309e40 (496 B) the Medius login answered: its session, user name
   (at most 15) and ids kept (state 1); every error 4 */
#pragma global_optimizer off
void NetCallback_MediusLogin(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    s32 n;

    CONN_S32(g_mediusConnection, CONN_LAST_STATUS) = R_STATUS(r);
    switch (R_STATUS(r)) {
    case 0:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 1;
        memcpy((u8 *)g_mediusConnection + CONN_SESSION, r + 0x28, 0x9c);
        n = NetMin_(strlen((const char *)r + 0x30), 0xf);
        strncpy((char *)g_mediusConnection + CONN_USER, (const char *)r + 0x30, n);
        ((char *)((MediusConnView *)g_mediusConnection)->user)[n] = 0;
        CONN_S32(g_mediusConnection, CONN_USER_ID) = R_S32(r, 0x40);
        CONN_S32(g_mediusConnection, CONN_RESULT) = R_S32(r, 0x5c);
        break;
    case -0x3c7:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 4;
        break;
    case -0x3e3:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 4;
        break;
    case -0x3d2:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 4;
        break;
    case -0x3e6:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 4;
        break;
    case -0x3dd:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 4;
        break;
    case -0x3e5:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 4;
        break;
    case -0x3db:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 4;
        break;
    case -0x3dc:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 4;
        break;
    case -0x3df:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 4;
        break;
    default:
        CONN_U8(g_mediusConnection, CONN_LOGIN_STATE) = 4;
        break;
    }
    CONN_S32(g_mediusConnection, CONN_LOGIN_STATUS) = R_STATUS(r);
}
#pragma global_optimizer reset

/* 0x0030a030 (232 B) a game of the Medius list (status 0: added; 1: none
   more - its end flag at +0x6c ends the list, state 5) */
void NetCallback_GameList(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    NetGameEntry *game;
    s32 now;

    switch (R_STATUS(r)) {
    case 0:
        Net_GetTime(&now);
        game = (NetGameEntry *)Mem_New(sizeof(NetGameEntry), kFile, 985);
        game->id = R_S32(r, 0x1c);
        game->maxPlayers = R_S32(r, 0x60);
        game->players = R_S32(r, 0x68);
        snprintf(game->name, sizeof(game->name), (const char *)r + 0x20);
        if (CONN_PTR(g_mediusConnection, CONN_GAMES) != NULL)
            ContainerList_GameEntry_Add((ContainerList *)CONN_PTR(g_mediusConnection, CONN_GAMES),
                                        game);
        if (R_S8(r, 0x6c) != 0)
            CONN_U8(g_mediusConnection, CONN_LIST_STATE) = 5;
        break;
    case 1:
        if (R_S8(r, 0x6c) != 0) {
            MediusNetworkConnection_BackPage(g_mediusConnection);
            CONN_U8(g_mediusConnection, CONN_LIST_STATE) = 5;
        }
        break;
    }
}

/* 0x0030a120 (64 B) a Medius game joined (r +0x1c 0): its id kept, state 3 */
void NetCallback_MediusJoined(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    switch (R_S32(r, 0x1c)) {
    case 0:
        if (g_mediusConnection != NULL) {
            CONN_S32(g_mediusConnection, CONN_JOINED_ID) = R_STATUS(r);
            CONN_U8(g_mediusConnection, CONN_LIST_STATE) = 3;
        }
        break;
    }
}

/* 0x0030a160 (160 B) the Medius account made: its session, user name and
   ids kept (state 7, else 11) */
void NetCallback_MediusAccount(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    switch (R_STATUS(r)) {
    case 0:
        memcpy((u8 *)g_mediusConnection + CONN_SESSION, r + 0x20, 0x9c);
        snprintf((char *)g_mediusConnection + CONN_USER, 0x10, (const char *)r + 0x28);
        CONN_S32(g_mediusConnection, CONN_USER_ID) = R_S32(r, 0x38);
        CONN_S32(g_mediusConnection, CONN_RESULT) = R_S32(r, 0x54);
        CONN_U8(g_mediusConnection, CONN_ACCOUNT_STATE) = 7;
        break;
    default:
        CONN_U8(g_mediusConnection, CONN_ACCOUNT_STATE) = 0xb;
        break;
    }
}

/* 0x0030a200 (268 B) the lobby page's two requests (QuadzillaUIPages'
   step 3): each answer noted ("1" the one, the other); both - the page on
   to step 5. A failure: step 7 */
void NetCallback_LobbyBoth(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    static s32 s_first = 0;                     /* 0x004b7ce0, guarded */
    static s32 s_second = 0;                    /* 0x004b7ce8, guarded */
    QuadzillaUIPageMultiPlayerSelect *page = (QuadzillaUIPageMultiPlayerSelect *)UI_PAGE();
    s32 status = R_STATUS(r);

    switch (status) {
    case 0:
        if (page->netState != 7) {
            if (strcmp((const char *)r, "1") == 0)
                s_first = 1;
            else
                s_second = 1;
        }
        if (s_second == 1 && s_first == 1) {
            s_second = 0;
            s_first = 0;
            page->netState = 5;
        }
        break;
    case MEDIUS_FAIL_A:
        page->netState = 7;
        break;
    default:
        page->netState = 7;
        break;
    }
}

/* 0x0030a310 (92 B) the lobby page's first request (step 1): on to step 3
   (also on -0x3d4), else 7 */
void NetCallback_LobbyFirst(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    QuadzillaUIPageMultiPlayerSelect *page = (QuadzillaUIPageMultiPlayerSelect *)UI_PAGE();

    switch (R_STATUS(r)) {
    case 0:
    case -0x3d4:
        page->netState = 3;
        break;
    case MEDIUS_FAIL_A:
        page->netState = 7;
        break;
    default:
        page->netState = 7;
        break;
    }
}

/* 0x0030a370 (64 B) the Medius logoff answered (0 or -0x3d8): state 8 */
void NetCallback_MediusLogoff(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    s32 status = R_STATUS(r);

    switch (status) {
    case 0:
        CONN_U8(g_mediusConnection, CONN_LOGOFF_STATE) = 8;
        break;
    case MEDIUS_FAIL_A:
        CONN_U8(g_mediusConnection, CONN_LOGOFF_STATE) = 8;
        break;
    }
}

/* 0x0030a3c0 (112 B) the legal page's policy text (r +0x1c; +0x11c the
   last piece), else the page failed */
void NetCallback_Policy(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    QuadzillaUIOnlineLegal *page = (QuadzillaUIOnlineLegal *)UI_PAGE();
    s32 status = R_STATUS(r);
    s8 last = R_S8(r, 0x11c);

    switch (status) {
    case 0:
        QuadzillaUIOnlineLegal_AddPolicy(page, (const char *)r + 0x1c, last);
        break;
    case -0x3dc:
    case -0x3dd:
    default:
        QuadzillaUIOnlineLegal_Fail(page);
        break;
    }
}

/* 0x0030a430 (176 B) the legal page's announcements (one each, +0x408 the
   last; status 1 none), else the page failed */
void NetCallback_Announcements(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    QuadzillaUIOnlineLegal *page = (QuadzillaUIOnlineLegal *)UI_PAGE();
    s32 status = R_STATUS(r);

    switch (status) {
    case 0:
        QuadzillaUIOnlineLegal_AddAnnouncement(page, (const char *)r + 0x20);
        if (R_S8(r, 0x408) != 0)
            QuadzillaUIOnlineLegal_ShowAnnouncements(page);
        break;
    case 1:
        QuadzillaUIOnlineLegal_ShowAnnouncements(page);
        break;
    case -0x3dc:
    case -0x3dd:
    default:
        QuadzillaUIOnlineLegal_Fail(page);
        break;
    }
}

/* 0x0030a4e0 (188 B) an MGCL game joined (r +0x15: 0 state 5, the session
   kept by both connections; -16 8; -15 9; -8 10; else 11) */
void NetCallback_MgclJoin(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    s8 result = R_S8(r, 0x15);

    switch (result) {
    case 0:
        CONN_U8(g_mgclConnection, CONN_JOIN_STATE) = 5;
        CONN_S32(g_mgclConnection, CONN_RESULT) = R_STATUS(r);
        CONN_S32(g_mediusConnection, CONN_RESULT) = R_STATUS(r);
        break;
    case -0x10:
        CONN_U8(g_mgclConnection, CONN_JOIN_STATE) = 8;
        CONN_S32(g_mgclConnection, CONN_RESULT) = R_STATUS(r);
        break;
    case -0xf:
        CONN_U8(g_mgclConnection, CONN_JOIN_STATE) = 9;
        break;
    case -8:
        CONN_U8(g_mgclConnection, CONN_JOIN_STATE) = 10;
        break;
    default:
        CONN_U8(g_mgclConnection, CONN_JOIN_STATE) = 0xb;
        break;
    }
}

/* 0x0030a5a0 (72 B) MGCL connected (handle; < 0 failed: state 11, else 3) */
void NetCallback_MgclConnected(s32 handle)
{
    if (handle >= 0) {
        CONN_S32(g_mgclConnection, CONN_HANDLE) = handle;
        CONN_U8(g_mgclConnection, CONN_CONNECT_STATE) = 3;
    } else {
        CONN_S32(g_mgclConnection, CONN_HANDLE) = -1;
        CONN_U8(g_mgclConnection, CONN_CONNECT_STATE) = 0xb;
    }
}

/* 0x0030a5f0 (148 B) the MGCL account's name (r +0x90, at most 16; state
   1, else 4) */
void NetCallback_MgclName(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    s32 n;

    switch (R_S8(r, 0x15)) {
    case 0:
        CONN_U8(g_mgclConnection, CONN_NAME_STATE) = 1;
        n = strlen((const char *)r + 0x90);
        n = (0x10 < n) ? 0x10 : n;
        strncpy((char *)g_mgclConnection + CONN_NAME, (const char *)&r[0x90], n);
        {
            u8 *p = (u8 *)g_mgclConnection;

            p[n + CONN_NAME] = 0;
        }
        break;
    default:
        CONN_U8(g_mgclConnection, CONN_NAME_STATE) = 4;
        break;
    }
}

/* 0x0030a690 (212 B) the MGCL login answered: its session, user name and
   ids kept (state 1, else 4) */
void NetCallback_MgclLogin(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    s32 n;

    switch (R_S8(r, 0x15)) {
    case 0:
        CONN_U8(g_mgclConnection, CONN_LOGIN_STATE) = 1;
        memcpy((u8 *)g_mgclConnection + CONN_SESSION, r + 0x18, 0x9c);
        n = strlen((const char *)&r[0x20]);
        n = (0xf < n) ? 0xf : n;
        strncpy((char *)g_mgclConnection + CONN_USER, (const char *)r + 0x20, n);
        {
            u8 *p = (u8 *)g_mgclConnection;

            p[n + CONN_USER] = 0;
        }
        CONN_S32(g_mgclConnection, CONN_USER_ID) = R_S32(r, 0x30);
        CONN_S32(g_mgclConnection, CONN_RESULT) = R_S32(r, 0x4c);
        break;
    default:
        CONN_U8(g_mgclConnection, CONN_LOGIN_STATE) = 4;
        break;
    }
}

/* 0x0030a770 (204 B) a player (name) asking to join this console's MGCL
   game: let in (0) while it takes players and has room (else -12); the
   answer sent, an accepted player counted. The answer */
s8 NetCallback_MgclJoinRequest(s32 a0, s32 a1, s32 a2, const char *name)
{
    u8 reply[0x68];
    s32 r;

    memset(reply, 0, sizeof(reply));
    snprintf((char *)reply, 0x15, name);
    snprintf((char *)reply + 0x16, 0x11, "1");
    if (CONN_S32(g_mgclConnection, CONN_PEERS) < CONN_S32(g_mgclConnection, CONN_MAX_PEERS) &&
        CONN_S32(g_mgclConnection, CONN_OPEN) == 2)
        reply[0x15] = 0;
    else
        ((s8 *)reply)[0x15] = -0xc;
    r = MgclLib_003b19e8(reply);
    if (r != 0)
        return r;
    if (((s8 *)reply)[0x15] == 0)
        CONN_S32(g_mgclConnection, CONN_PEERS)++;
    return ((s8 *)reply)[0x15];
}

/* 0x0030a840 (32 B) the MGCL session's id (r +0x18) */
void NetCallback_MgclStatus(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    s32 id = R_STATUS(r);

    CONN_S32(g_mgclConnection, CONN_SESSION_ID) = id;
    CONN_S32(g_mgclConnection, CONN_RESULT) = id;
}

/* 0x0030a860 (64 B) an MGCL game ended (r +0x15: 0 state 2, else 3) */
void NetCallback_MgclEnded(s32 a0, s32 a1, s32 a2, const u8 *r)
{
    switch (R_S8(r, 0x15)) {
    case 0:
        CONN_U8(g_mgclConnection, CONN_END_STATE) = 2;
        break;
    default:
        CONN_U8(g_mgclConnection, CONN_END_STATE) = 3;
        break;
    }
}

/* 0x0030a8a0 (124 B) ContainerList<NetGameEntry *>::Add (grown by growBy
   when full). Whether added */
int ContainerList_GameEntry_Add(ContainerList *self, NetGameEntry *item)
{
    if (!(self->count < self->capacity ||
        ContainerList_GameEntry_Grow(self, self->count + self->growBy) != 0)) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x0030a920 (152 B) ContainerList<NetGameEntry *>::Grow to capacity
   (never shrunk). Whether grown */
int ContainerList_GameEntry_Grow(ContainerList *self, s32 capacity)
{
    void **items;
    void **old;

    if (capacity <= self->capacity)
        return 0;
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}
