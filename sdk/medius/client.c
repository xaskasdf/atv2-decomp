// cc: 2.96 -O2 -G0
/* Medius client library 1.41.0022: the interface of the game (sessions, accounts, channels, games, clans).
   Each function sends one message and remembers the function to call when the answer arrives. */
#include "medius.h"

int GetRtTime(int *time); /* 0x003973d0 */
int SendMessage(char flags, unsigned int connection, int to, unsigned int msgClass, unsigned int type, int size, void *message); /* 0x00398010 */
int InitInitParams(DmeInitParams *params); /* 0x00399490 */
int Init(DmeInitParams *params, DmeInitResult *result); /* 0x003994d8 */
int InitConnectParams(DmeConnectParams *params); /* 0x0039a040 */
int Connect(DmeConnectParams *params, DmeResult *result); /* 0x0039a0a0 */
int InitNatParams(DmeNatParams *params); /* 0x0039acc8 */
int RequestNat(DmeNatParams *params, DmeResult *result); /* 0x0039ad08 */
int UpdateNetwork(void); /* 0x0039e778 */
int Disconnect(unsigned int connection); /* 0x0039ea30 */
int Shutdown(void); /* 0x0039ec40 */
int sprintf(char *, const char *, ...); /* 0x0036f400 */
int MediusRegisterMessages(void); /* 0x003a5ae8 */
int MediusTerminateString(char *text, int size); /* 0x003abdf0 */
int MakeMessageID(const char *name, int number, int unused, char *id); /* 0x003abe18 */
extern char g_mediusSessionKey[]; /* 0x0041d368 */
extern int g_typeWorldReport; /* 0x005255ec */
extern int g_typePlayerReport; /* 0x005255f0 */
extern int g_typeEndGameReport; /* 0x005255f4 */
extern int g_typeSessionBeginRequest; /* 0x005255fc */
extern int g_typeSessionEndRequest; /* 0x00525604 */
extern int g_typeAccountGetIDRequest; /* 0x0052560c */
extern int g_typeAccountLoginRequest; /* 0x00525614 */
extern int g_typeAccountLogoutRequest; /* 0x0052561c */
extern int g_typeAccountRegistrationRequest; /* 0x00525624 */
extern int g_typeAccountGetProfileRequest; /* 0x0052562c */
extern int g_typeAccountUpdateProfileRequest; /* 0x00525634 */
extern int g_typeAccountUpdatePasswordRequest; /* 0x0052563c */
extern int g_typeAccountUpdateStatsRequest; /* 0x00525644 */
extern int g_typeAccountDeleteRequest; /* 0x0052564c */
extern int g_typeAnonymousLoginRequest; /* 0x00525654 */
extern int g_typeCreateChannelRequest; /* 0x0052565c */
extern int g_typeCreateGameRequest; /* 0x00525664 */
extern int g_typeCreateWorldRequest; /* 0x0052566c */
extern int g_typeJoinGameRequest; /* 0x00525674 */
extern int g_typeJoinChannelRequest; /* 0x0052567c */
extern int g_typeGameListRequest; /* 0x0052568c */
extern int g_typeChannelListRequest; /* 0x00525694 */
extern int g_typeChannelPlayerListRequest; /* 0x0052569c */
extern int g_typeGamePlayerListRequest; /* 0x005256a4 */
extern int g_typePlayerInfoRequest; /* 0x005256ac */
extern int g_typeGameInfoRequest; /* 0x005256b4 */
extern int g_typeChannelInfoRequest; /* 0x005256bc */
extern int g_typeFindWorldByNameRequest; /* 0x005256c4 */
extern int g_typeFindPlayerRequest; /* 0x005256cc */
extern int g_typeChatMessage; /* 0x005256d4 */
extern int g_typeBuddyListRequest; /* 0x005256dc */
extern int g_typeBuddyAddRequest; /* 0x005256e4 */
extern int g_typeBuddyAddForwardResponse; /* 0x005256f0 */
extern int g_typeBuddyRemoveRequest; /* 0x005256f4 */
extern int g_typeBuddyAddConfirmRequest; /* 0x005256fc */
extern int g_typePolicyRequest; /* 0x00525704 */
extern int g_typeUserStateUpdate; /* 0x0052570c */
extern int g_typeAnnouncementRequest; /* 0x00525710 */
extern int g_typeAllAnnouncementsRequest; /* 0x00525714 */
extern int g_typeSetGameListFilterRequest; /* 0x0052571c */
extern int g_typeClearGameListFilterRequest; /* 0x00525724 */
extern int g_typeGetGameListFilterRequest; /* 0x0052572c */
extern int g_typeGetMyIPRequest; /* 0x00525734 */
extern int g_typeVersionServerRequest; /* 0x0052573c */
extern int g_typeGetWorldSecurityLevelRequest; /* 0x0052580c */
extern int g_typeSetLobbyFilterRequest; /* 0x00525814 */
extern int g_typeLocationsRequest; /* 0x0052581c */
extern int g_typePickLocationRequest; /* 0x00525824 */
extern int g_typeLadderPositionRequest; /* 0x00525834 */
extern int g_typeLadderListRequest; /* 0x0052583c */
extern int g_typeIgnoreAddRequest; /* 0x00525844 */
extern int g_typeKeyLookupRequest; /* 0x0052584c */
extern int g_typeTotalUsersRequest; /* 0x00525858 */
extern int g_typeTotalGamesRequest; /* 0x00525860 */
extern int g_typeUniverseListRequest; /* 0x00525868 */
extern int g_typeTotalRankingsRequest; /* 0x00525870 */
extern Callback g_onSystemMessage; /* 0x0041d384 */
extern Callback g_onSessionBeginResponse; /* 0x0041d388 */
extern Callback g_onSessionEndResponse; /* 0x0041d38c */
extern Callback g_onAccountGetIDResponse; /* 0x0041d390 */
extern Callback g_onAccountLoginResponse; /* 0x0041d394 */
extern Callback g_onAccountLogoutResponse; /* 0x0041d398 */
extern Callback g_onAccountRegistrationResponse; /* 0x0041d39c */
extern Callback g_onAccountUpdateProfileResponse; /* 0x0041d3a0 */
extern Callback g_onAccountUpdatePasswordResponse; /* 0x0041d3a4 */
extern Callback g_onAccountUpdateStatsResponse; /* 0x0041d3a8 */
extern Callback g_onAccountGetProfileResponse; /* 0x0041d3ac */
extern Callback g_onAccountDeleteResponse; /* 0x0041d3b0 */
extern Callback g_onAnonymousLoginResponse; /* 0x0041d3b4 */
extern Callback g_onChannelPlayerListResponse; /* 0x0041d3b8 */
extern Callback g_onGamePlayerListResponse; /* 0x0041d3bc */
extern Callback g_onCreateChannelResponse; /* 0x0041d3c0 */
extern Callback g_onCreateGameResponse; /* 0x0041d3c4 */
extern Callback g_onCreateWorldResponse; /* 0x0041d3c8 */
extern Callback g_onJoinGameResponse; /* 0x0041d3cc */
extern Callback g_onJoinChannelResponse; /* 0x0041d3d0 */
extern Callback g_onGameListResponse; /* 0x0041d3d4 */
extern Callback g_onChannelListResponse; /* 0x0041d3d8 */
extern Callback g_onPlayerInfoResponse; /* 0x0041d3dc */
extern Callback g_onGameInfoResponse; /* 0x0041d3e0 */
extern Callback g_onChannelInfoResponse; /* 0x0041d3e4 */
extern Callback g_onFindWorldByNameResponse; /* 0x0041d3e8 */
extern Callback g_onFindPlayerResponse; /* 0x0041d3ec */
extern Callback g_onChatForwardMessage; /* 0x0041d3f0 */
extern Callback g_onBuddyListResponse; /* 0x0041d3f4 */
extern Callback g_onBuddyAddResponse; /* 0x0041d3f8 */
extern Callback g_onBuddyRemoveResponse; /* 0x0041d3fc */
extern Callback g_onBuddyAddForwardRequest; /* 0x0041d400 */
extern Callback g_onBuddyAddConfirmResponse; /* 0x0041d404 */
extern Callback g_onPolicyResponse; /* 0x0041d408 */
extern Callback g_onAnnouncementResponse; /* 0x0041d40c */
extern Callback g_onSetGameListFilterResponse; /* 0x0041d410 */
extern Callback g_onClearGameListFilterResponse; /* 0x0041d414 */
extern Callback g_onGetGameListFilterResponse; /* 0x0041d418 */
extern Callback g_onVersionServerResponse; /* 0x0041d41c */
extern Callback g_onGetMyIPResponse; /* 0x0041d420 */
extern Callback g_onGetWorldSecurityLevelResponse; /* 0x0041d424 */
extern Callback g_onSetLobbyFilterResponse; /* 0x0041d428 */
extern Callback g_onLocationsResponse; /* 0x0041d42c */
extern Callback g_onPickLocationResponse; /* 0x0041d430 */
extern Callback g_onLadderPositionResponse; /* 0x0041d434 */
extern Callback g_onLadderListResponse; /* 0x0041d438 */
extern Callback g_onIgnoreAddResponse; /* 0x0041d43c */
extern Callback g_onKeyLookupResponse; /* 0x0041d440 */
extern Callback g_onServerNotice; /* 0x0041d444 */
extern Callback g_onTotalUsersResponse; /* 0x0041d448 */
extern Callback g_onTotalGamesResponse; /* 0x0041d44c */
extern Callback g_onUniverseListResponse; /* 0x0041d450 */
extern Callback g_onTotalRankingsResponse; /* 0x0041d454 */

#define SEND_RELIABLE 64
#define LOBBY_SERVER 0xffff

typedef void (*ConnectCallback)(int connection);

typedef struct {
    int allocator;
    Callback onChatForward;
    Callback onBuddyAddForward;
    Callback onSystemMessage;
    Callback onServerNotice;
    unsigned int updateInterval;
    int maxClients;
    int appId;
} MediusInitParams;

typedef struct {
    Callback onChatForward;
    Callback onBuddyAddForward;
    Callback onSystemMessage;
    Callback onServerNotice;
    unsigned int updateInterval;
} MediusCallbacks;

typedef struct {
    ConnectInfo info;
    ConnectCallback onConnect;
    void *onJoin;
    void *onLeave;
} MediusConnectParams;

typedef struct {
    int connection;
    int error;
} MediusConnectResult;

/* state of the search of our address, which a game or a join in peer-to-peer waits for */
enum { NAT_NONE, NAT_READY, NAT_FAILED, NAT_WAITING };
enum { PEER_TO_PEER = 2 };
enum { PENDING_CREATE_GAME = 17, PENDING_JOIN_GAME = 42 };

ConnectCallback MediusGetConnectCallback(void); /* 0x003ac630 */
int MediusDisconnect(void); /* 0x003acce8 */

extern short g_mediusInitialized; /* 0x0041d358 */
extern int g_mediusConnection; /* 0x0041d35c */
extern unsigned int g_updateInterval; /* 0x0041d360 */
extern unsigned int g_mediusLastTime; /* 0x0041d364 */
extern int g_mediusMaxClients; /* 0x0041d37c */
extern int g_netError; /* 0x0041d380 */
extern int g_mediusNatState; /* 0x0041d458 */
extern int g_mediusPendingType; /* 0x0041d45c */
extern ConnectCallback g_mediusOnConnect; /* 0x0041d460 */
extern int g_messageNumber; /* 0x0041d464 */
NetAddress g_mediusServerAddress; /* 0x00511478 */
NetAddressList g_mediusOurAddress; /* 0x00511490 */
JoinGameRequest g_pendingJoin; /* 0x005114c0 */
CreateGameRequest g_pendingCreate; /* 0x00511540 */

/* 0x003abef8 (120 B) */
void MediusSetServerAddress(NetAddress *address)
{
    NetAddress copy = *address;
    g_mediusServerAddress = copy;
}

/* 0x003abf70 (64 B) */
void MediusGetServerAddress(NetAddress *address)
{
    *address = g_mediusServerAddress;
}

/* 0x003abfb0 (16 B) */
void MediusSetNatState(int state)
{
    g_mediusNatState = state;
}

/* 0x003abfc0 (16 B) */
int MediusGetNatState(void)
{
    return g_mediusNatState;
}

/* 0x003abfd0 (216 B) */
void MediusSetOurAddress(NetAddressList *address)
{
    NetAddressList copy = *address;
    g_mediusOurAddress = copy;
}

/* 0x003ac0a8 (112 B) */
void MediusGetOurAddress(NetAddressList *address)
{
    *address = g_mediusOurAddress;
}

/* 0x003ac118 (88 B) the network layer found our address, or not */
void MediusOnNatAnswer(NatAnswer *answer)
{
    if (answer->failed != 0) {
        MediusSetNatState(NAT_FAILED);
    } else if (answer->found == 0) {
        MediusSetNatState(NAT_FAILED);
    } else {
        MediusSetOurAddress(&answer->address);
        MediusSetNatState(NAT_READY);
    }
}

/* 0x003ac170 (416 B) keeps the message to send when our address is known */
void MediusSetPending(int type, void *message)
{
    g_mediusPendingType = type;
    switch (type) {
    case PENDING_JOIN_GAME:
        memcpy(&g_pendingJoin, message, sizeof(JoinGameRequest));
        break;
    case PENDING_CREATE_GAME:
        memcpy(&g_pendingCreate, message, sizeof(CreateGameRequest));
        break;
    }
}

/* 0x003ac310 (16 B) */
void MediusGetPendingType(int *type)
{
    *type = g_mediusPendingType;
}

/* 0x003ac320 (416 B) */
void MediusGetPending(void *message)
{
    switch (g_mediusPendingType) {
    case PENDING_JOIN_GAME:
        memcpy(message, &g_pendingJoin, sizeof(JoinGameRequest));
        break;
    case PENDING_CREATE_GAME:
        memcpy(message, &g_pendingCreate, sizeof(CreateGameRequest));
        break;
    }
}

/* 0x003ac4c0 (280 B) */
int MediusSendPending(void)
{
    JoinGameRequest join;
    CreateGameRequest create;
    int type;
    int err = 0;

    if (MediusGetNatState() == NAT_FAILED) {
        MediusSetNatState(NAT_NONE);
        return MediusErrorGeneral;
    }
    if (MediusGetNatState() == NAT_READY) {
        MediusSetNatState(NAT_NONE);
        MediusGetPendingType(&type);
        switch (type) {
        case PENDING_JOIN_GAME:
            MediusGetPending(&join);
            MediusGetOurAddress(&join.addressList);
            err = SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeJoinGameRequest, sizeof(JoinGameRequest), &join);
            break;
        case PENDING_CREATE_GAME:
            MediusGetPending(&create);
            MediusGetOurAddress(&create.addressList);
            err = SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeCreateGameRequest, sizeof(CreateGameRequest), &create);
            break;
        }
        if (err != 0) return MediusErrorGeneral;
    }
    return 0;
}

/* 0x003ac5d8 (72 B) */
void MediusOnConnect(int connection, int result)
{
    if (result == 1) g_mediusConnection = connection;
    else g_mediusConnection = connection;     /* the same: what is left of a message of error, see the report library */
    if (MediusGetConnectCallback() != 0) MediusGetConnectCallback()(g_mediusConnection);
}

/* 0x003ac620 (16 B) */
void MediusSetConnectCallback(ConnectCallback callback)
{
    g_mediusOnConnect = callback;
}

/* 0x003ac630 (16 B) */
ConnectCallback MediusGetConnectCallback(void)
{
    return g_mediusOnConnect;
}

/* 0x003ac640 (16 B) */
void ClearConnectCallback(void)
{
    g_mediusOnConnect = 0;
}

/* 0x003ac650 (264 B) starts the network layer and this library */
int MediusInitialize(MediusInitParams *params, int *result)
{
    DmeInitParams init;
    DmeInitResult initResult;

    if (g_mediusInitialized == 1) {
        *result = -1;
        return -1;
    }
    MediusSetNatState(NAT_NONE);
    InitInitParams(&init);
    init.allocator = params->allocator;
    g_mediusMaxClients = params->maxClients;
    init.appId = params->appId;
    if (Init(&init, &initResult) != 0) {
        *result = -1;
        return -1;
    }
    g_onChatForwardMessage = params->onChatForward;
    g_onBuddyAddForwardRequest = params->onBuddyAddForward;
    g_onSystemMessage = params->onSystemMessage;
    g_onServerNotice = params->onServerNotice;
    g_updateInterval = params->updateInterval;
    GetRtTime(&g_mediusLastTime);
    if (MediusRegisterMessages() != 0) {
        *result = -1;
        return -1;
    }
    g_mediusInitialized = 1;
    *result = 0;
    return 0;
}

/* 0x003ac758 (216 B) starts this library alone: the network layer runs already */
int MediusInitializeOnly(MediusCallbacks *params, int *result)
{
    if (g_mediusInitialized == 1) {
        *result = -1;
        return -1;
    }
    MediusSetNatState(NAT_NONE);
    g_onChatForwardMessage = params->onChatForward;
    g_onBuddyAddForwardRequest = params->onBuddyAddForward;
    g_onSystemMessage = params->onSystemMessage;
    g_onServerNotice = params->onServerNotice;
    g_updateInterval = params->updateInterval;
    GetRtTime(&g_mediusLastTime);
    if (MediusRegisterMessages() != 0) {
        *result = -1;
        return -1;
    }
    g_mediusInitialized = 1;
    *result = 0;
    return 0;
}

/* 0x003ac830 (296 B) when the library was compiled: mm.dd.yyyy.hh.mm.ss */
int MediusGetBuildTimeStamp(char *stamp)
{
    char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec\0";
    char month[4];
    char *date = "Sep  4 2002";         /* __DATE__ */
    char *time = "11:01:03";            /* __TIME__ */
    int number;

    sprintf(month, "%.3s", date);
    number = (strstr(months, month) - months) / 3 + 1;
    sprintf(stamp, "%.2d.%.2d.%.4s.%.2s.%.2s.%.2s", number, atoi(date + 4), date + 7, time, time + 3, time + 6);
    return 0;
}

/* 0x003ac958 (40 B) */
int MediusGetVersion(char *version)
{
    strncpy(version, "Medius Client Library Version 1.41.0022", 40);
    return 0;
}

/* 0x003ac980 (120 B) */
int MediusVersionServer(VersionServerRequest *message, Callback callback)
{
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onVersionServerResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeVersionServerRequest, sizeof(VersionServerRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ac9f8 (96 B) */
int MediusGetSessionKey(char *key)
{
    if (g_mediusSessionKey[0] == 0) return MediusErrorSessionInactive;
    strncpy(key, g_mediusSessionKey, strlen(g_mediusSessionKey) + 1);
    return 0;
}

/* 0x003aca58 (96 B) stops this library and the network layer */
int MediusClose(void)
{
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection >= 0) MediusDisconnect();
    if (Shutdown() != 0) return MediusErrorClosing;
    g_mediusInitialized = 0;
    return 0;
}

/* 0x003acab8 (40 B) stops this library alone */
int MediusCloseOnly(void)
{
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    g_mediusInitialized = 0;
    return 0;
}

/* 0x003acae0 (520 B) */
int MediusConnect(MediusConnectParams *params, MediusConnectResult *result)
{
    DmeConnectParams connect;
    DmeResult answer;

    if (g_mediusInitialized != 1) {
        result->error = MediusErrorNotInitialized;
        result->connection = -1;
        return MediusErrorNotInitialized;
    }
    if (g_mediusConnection >= 0) {
        result->error = MediusErrorAlreadyConnected;
        result->connection = -1;
        return MediusErrorAlreadyConnected;
    }
    InitConnectParams(&connect);
    connect.info = params->info;
    connect.maxClients = g_mediusMaxClients;
    if (params->onConnect != 0) {
        MediusSetConnectCallback(params->onConnect);
        connect.onConnect = (void (*)(int, int, int, int))MediusOnConnect;       /* it takes only the first two */
    } else {
        MediusSetConnectCallback(0);
    }
    connect.onJoin = params->onJoin;
    connect.onLeave = params->onLeave;
    if (Connect(&connect, &answer) != 0) {
        result->error = MediusErrorConnecting;
        result->connection = answer.connection;
        ClearConnectCallback();
        return MediusErrorConnecting;
    }
    if (params->onConnect == 0) {
        g_mediusConnection = answer.connection;
        result->connection = answer.connection;
        result->error = 0;
    }
    return 0;
}

/* 0x003acce8 (104 B) */
int MediusDisconnect(void)
{
    int err;

    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    err = Disconnect(g_mediusConnection);
    g_mediusConnection = -1;
    if (err != 0) return MediusErrorDisconnecting;
    return 0;
}

/* 0x003acd50 (160 B) to call often: network, and messages which wait */
int MediusUpdate(void)
{
    unsigned int now = 0;
    int err;

    GetRtTime(&now);
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    err = MediusSendPending();
    if (err != 0) return err;
    if (now - g_mediusLastTime > g_updateInterval) {
        if (g_mediusSessionKey[0] != 0) {
            if (g_mediusConnection >= 0) g_mediusLastTime = now;
        }
    }
    err = UpdateNetwork();
    if (err != 0) {
        g_netError = err;
        return MediusErrorGeneral;
    }
    return 0;
}

/* 0x003acdf0 (136 B) the same without the network layer */
int MediusUpdateOnly(void)
{
    unsigned int now = 0;
    int err;

    GetRtTime(&now);
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    err = MediusSendPending();
    if (err != 0) return err;
    if (now - g_mediusLastTime > g_updateInterval) {
        if (g_mediusSessionKey[0] != 0) {
            if (g_mediusConnection >= 0) g_mediusLastTime = now;
        }
    }
    return 0;
}

/* 0x003ace78 (136 B) */
int MediusUserStateUpdate(UserStateUpdate *message)
{
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeUserStateUpdate, sizeof(UserStateUpdate), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003acf00 (160 B) */
int MediusSessionBegin(SessionBeginRequest *message, Callback callback)
{
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    g_onSessionBeginResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeSessionBeginRequest, sizeof(SessionBeginRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003acfa0 (176 B) */
int MediusSessionEnd(SessionEndRequest *message, Callback callback)
{
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    g_onSessionEndResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeSessionEndRequest, sizeof(SessionEndRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad050 (184 B) */
int MediusAccountLogin(AccountLoginRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->username, sizeof(message->username));
    MediusTerminateString(message->password, sizeof(message->password));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAccountLoginResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAccountLoginRequest, sizeof(AccountLoginRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad108 (160 B) */
int MediusAccountLogout(AccountLogoutRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAccountLogoutResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAccountLogoutRequest, sizeof(AccountLogoutRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad1a8 (160 B) */
int MediusAccountGetProfile(AccountGetProfileRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAccountGetProfileResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAccountGetProfileRequest, sizeof(AccountGetProfileRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad248 (184 B) */
int MediusAccountRegistration(AccountRegistrationRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->accountName, sizeof(message->accountName));
    MediusTerminateString(message->password, sizeof(message->password));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAccountRegistrationResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAccountRegistrationRequest, sizeof(AccountRegistrationRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad300 (184 B) */
int MediusAccountUpdatePassword(AccountUpdatePasswordRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->oldPassword, sizeof(message->oldPassword));
    MediusTerminateString(message->newPassword, sizeof(message->newPassword));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAccountUpdatePasswordResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAccountUpdatePasswordRequest, 432, message) != 0) return MediusErrorSendingMessage;    /* [sic] 102 bytes */
    return 0;
}

/* 0x003ad3b8 (168 B) */
int MediusAccountUpdateStats(AccountUpdateStatsRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->stats, sizeof(message->stats));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAccountUpdateStatsResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAccountUpdateStatsRequest, sizeof(AccountUpdateStatsRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad460 (304 B) */
int MediusAccountUpdateProfile(AccountUpdateProfileRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->firstName, sizeof(message->firstName));
    MediusTerminateString(message->lastName, sizeof(message->lastName));
    MediusTerminateString(message->street1, sizeof(message->street1));
    MediusTerminateString(message->street2, sizeof(message->street2));
    MediusTerminateString(message->city, sizeof(message->city));
    MediusTerminateString(message->stateName, sizeof(message->stateName));
    MediusTerminateString(message->country, sizeof(message->country));
    MediusTerminateString(message->state, sizeof(message->state));
    MediusTerminateString(message->zipCode, sizeof(message->zipCode));
    MediusTerminateString(message->phone, sizeof(message->phone));
    MediusTerminateString(message->email, sizeof(message->email));
    MediusTerminateString(message->extra, sizeof(message->extra));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAccountUpdateProfileResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAccountUpdateProfileRequest, sizeof(AccountUpdateProfileRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad590 (120 B) */
int MediusAccountDelete(AccountDeleteRequest *message, Callback callback)
{
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAccountDeleteResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAccountDeleteRequest, sizeof(AccountDeleteRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad608 (184 B) */
int MediusAnonymousLogin(AnonymousLoginRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->displayName, sizeof(message->displayName));
    MediusTerminateString(message->displayStats, sizeof(message->displayStats));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAnonymousLoginResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAnonymousLoginRequest, sizeof(AnonymousLoginRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad6c0 (184 B) */
int MediusCreateChannel(CreateChannelRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->channelName, sizeof(message->channelName));
    MediusTerminateString(message->password, sizeof(message->password));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onCreateChannelResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeCreateChannelRequest, sizeof(CreateChannelRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad778 (168 B) */
int MediusKeyLookup(KeyLookupRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->keyName, sizeof(message->keyName));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onKeyLookupResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeKeyLookupRequest, sizeof(KeyLookupRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad820 (288 B) a peer-to-peer game waits until our address is known */
int MediusCreateGame(CreateGameRequest *message, Callback callback)
{
    DmeNatParams request;
    DmeResult result;

    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->gameName, sizeof(message->gameName));
    MediusTerminateString(message->password, sizeof(message->password));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onCreateGameResponse = callback;
    if (message->hostType == PEER_TO_PEER) {
        if (InitNatParams(&request) != 0) return MediusErrorConnecting;
        MediusGetServerAddress(&request.server);
        request.callback = (void (*)(void *))MediusOnNatAnswer;
        MediusSetNatState(NAT_WAITING);
        MediusSetPending(PENDING_CREATE_GAME, message);
        if (RequestNat(&request, &result) != 0) {
            MediusSetNatState(NAT_NONE);
            return MediusErrorConnecting;
        }
        return 0;
    }
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeCreateGameRequest, sizeof(CreateGameRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad940 (184 B) */
int MediusCreateWorld(CreateWorldRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->worldName, sizeof(message->worldName));
    MediusTerminateString(message->password, sizeof(message->password));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onCreateWorldResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeCreateWorldRequest, sizeof(CreateWorldRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ad9f8 (272 B) */
int MediusJoinGame(JoinGameRequest *message, Callback callback)
{
    DmeNatParams request;
    DmeResult result;

    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->password, sizeof(message->password));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onJoinGameResponse = callback;
    if (message->joinType == PEER_TO_PEER) {
        if (InitNatParams(&request) != 0) return MediusErrorConnecting;
        MediusGetServerAddress(&request.server);
        request.callback = (void (*)(void *))MediusOnNatAnswer;
        MediusSetNatState(NAT_WAITING);
        MediusSetPending(PENDING_JOIN_GAME, message);
        if (RequestNat(&request, &result) != 0) {
            MediusSetNatState(NAT_NONE);
            return MediusErrorConnecting;
        }
        return 0;
    }
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeJoinGameRequest, sizeof(JoinGameRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003adb08 (168 B) */
int MediusJoinChannel(JoinChannelRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->password, sizeof(message->password));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onJoinChannelResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeJoinChannelRequest, sizeof(JoinChannelRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003adbb0 (160 B) */
int MediusGameList(GameListRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onGameListResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeGameListRequest, sizeof(GameListRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003adc50 (160 B) */
int MediusChannelList(ChannelListRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onChannelListResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeChannelListRequest, sizeof(ChannelListRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003adcf0 (160 B) */
int MediusChannelPlayerList(ChannelPlayerListRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onChannelPlayerListResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeChannelPlayerListRequest, sizeof(ChannelPlayerListRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003add90 (160 B) */
int MediusGamePlayerList(GamePlayerListRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onGamePlayerListResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeGamePlayerListRequest, sizeof(GamePlayerListRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ade30 (160 B) */
int MediusPlayerInfo(PlayerInfoRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onPlayerInfoResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typePlayerInfoRequest, sizeof(PlayerInfoRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003aded0 (160 B) */
int MediusGameInfo(GameInfoRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onGameInfoResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeGameInfoRequest, sizeof(GameInfoRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003adf70 (160 B) */
int MediusChannelInfo(ChannelInfoRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onChannelInfoResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeChannelInfoRequest, sizeof(ChannelInfoRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae010 (168 B) */
int MediusFindPlayer(FindPlayerRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->accountName, sizeof(message->accountName));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onFindPlayerResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeFindPlayerRequest, sizeof(FindPlayerRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae0b8 (168 B) */
int MediusFindWorldByName(FindWorldByNameRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->worldName, sizeof(message->worldName));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onFindWorldByNameResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeFindWorldByNameRequest, sizeof(FindWorldByNameRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae160 (152 B) */
int MediusChatMessage(ChatMessage *message)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->text, sizeof(message->text));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeChatMessage, sizeof(ChatMessage), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae1f8 (160 B) */
int MediusBuddyList(BuddyListRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onBuddyListResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeBuddyListRequest, sizeof(BuddyListRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae298 (160 B) */
int MediusBuddyAdd(BuddyAddRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onBuddyAddResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeBuddyAddRequest, sizeof(BuddyAddRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae338 (160 B) */
int MediusBuddyRemove(BuddyRemoveRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onBuddyRemoveResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeBuddyRemoveRequest, sizeof(BuddyRemoveRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae3d8 (160 B) */
int MediusBuddyAddConfirm(BuddyAddConfirmRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onBuddyAddConfirmResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeBuddyAddConfirmRequest, sizeof(BuddyAddConfirmRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae478 (136 B) */
int MediusBuddyAddForwardResponse(BuddyAddForwardResponse *message)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeBuddyAddForwardResponse, sizeof(BuddyAddForwardResponse), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae500 (160 B) */
int MediusPolicy(PolicyRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onPolicyResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typePolicyRequest, sizeof(PolicyRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae5a0 (136 B) */
int MediusPlayerReport(PlayerReport *message)
{
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->stats, sizeof(message->stats));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typePlayerReport, sizeof(PlayerReport), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae628 (152 B) */
int MediusWorldReport(WorldReport *message)
{
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->gameName, sizeof(message->gameName));
    MediusTerminateString(message->gameStats, sizeof(message->gameStats));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeWorldReport, sizeof(WorldReport), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae6c0 (152 B) */
int MediusEndGameReport(EndGameReport *message)
{
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    MediusTerminateString(message->winningTeam, sizeof(message->winningTeam));
    MediusTerminateString(message->winningPlayer, sizeof(message->winningPlayer));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeEndGameReport, sizeof(EndGameReport), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae758 (160 B) */
int MediusAnnouncement(AnnouncementRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAnnouncementResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAnnouncementRequest, sizeof(AnnouncementRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae7f8 (160 B) */
int MediusAllAnnouncements(AllAnnouncementsRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAnnouncementResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAllAnnouncementsRequest, sizeof(AllAnnouncementsRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae898 (160 B) */
int MediusSetGameListFilter(SetGameListFilterRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onSetGameListFilterResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeSetGameListFilterRequest, sizeof(SetGameListFilterRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae938 (160 B) */
int MediusClearGameListFilter(ClearGameListFilterRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onClearGameListFilterResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeClearGameListFilterRequest, sizeof(ClearGameListFilterRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003ae9d8 (160 B) */
int MediusGetGameListFilter(GetGameListFilterRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onGetGameListFilterResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeGetGameListFilterRequest, sizeof(GetGameListFilterRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003aea78 (144 B) a message ID of a session and a number which goes round */
int MediusMakeMessageID(char *sessionKey, int unused, char *id)
{
    MediusTerminateString(sessionKey, SESSION_KEY_SIZE);
    MediusTerminateString(id, MESSAGE_ID_SIZE);
    MakeMessageID(sessionKey, g_messageNumber, unused, id);
    if (g_messageNumber >= 999) g_messageNumber = 0;
    else g_messageNumber++;
    return 0;
}

/* 0x003aeb08 (40 B) */
int MediusSetChatCallback(Callback callback)
{
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    g_onChatForwardMessage = callback;
    return 0;
}

/* 0x003aeb30 (40 B) */
int MediusSetBuddyCallback(Callback callback)
{
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    g_onBuddyAddForwardRequest = callback;
    return 0;
}

/* 0x003aeb58 (40 B) */
int MediusSetSystemMessageCallback(Callback callback)
{
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    g_onSystemMessage = callback;
    return 0;
}

/* 0x003aeb80 (160 B) */
int MediusGetMyIP(GetMyIPRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onGetMyIPResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeGetMyIPRequest, sizeof(GetMyIPRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003aec20 (160 B) */
int MediusGetWorldSecurityLevel(GetWorldSecurityLevelRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onGetWorldSecurityLevelResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeGetWorldSecurityLevelRequest, sizeof(GetWorldSecurityLevelRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003aecc0 (160 B) */
int MediusSetLobbyFilter(SetLobbyFilterRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onSetLobbyFilterResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeSetLobbyFilterRequest, sizeof(SetLobbyFilterRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003aed60 (160 B) */
int MediusAccountGetID(AccountGetIDRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onAccountGetIDResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeAccountGetIDRequest, sizeof(AccountGetIDRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003aee00 (160 B) */
int MediusLocations(LocationsRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onLocationsResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeLocationsRequest, sizeof(LocationsRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003aeea0 (160 B) */
int MediusPickLocation(PickLocationRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onPickLocationResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typePickLocationRequest, sizeof(PickLocationRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003aef40 (16 B) */
int MediusGetNetError(void)
{
    return g_netError;
}

/* 0x003aef50 (160 B) */
int MediusLadderPosition(LadderPositionRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onLadderPositionResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeLadderPositionRequest, sizeof(LadderPositionRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003aeff0 (160 B) */
int MediusLadderList(LadderListRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onLadderListResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeLadderListRequest, sizeof(LadderListRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003af090 (160 B) */
int MediusIgnoreAdd(IgnoreAddRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onIgnoreAddResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeIgnoreAddRequest, sizeof(IgnoreAddRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003af130 (832 B) name of a MediusCallbackStatus */
char *MediusStatusName(int status)
{
    switch (status) {
    case MediusBeginSessionFailed: return "MediusBeginSessionFailed";
    case MediusAccountAlreadyExists: return "MediusAccountAlreadyExists";
    case MediusAccountNotFound: return "MediusAccountNotFound";
    case MediusAccountLoggedIn: return "MediusAccountLoggedIn";
    case MediusEndSessionFailed: return "MediusEndSessionFailed";
    case MediusLoginFailed: return "MediusLoginFailed";
    case MediusRegistrationFailed: return "MediusRegistrationFailed";
    case MediusIncorrectLoginStep: return "MediusIncorrectLoginStep";
    case MediusAlreadyLeaderOfClan: return "MediusAlreadyLeaderOfClan";
    case MediusWMError: return "MediusWMError";
    case MediusNotClanLeader: return "MediusNotClanLeader";
    case MediusPlayerNotPrivileged: return "MediusPlayerNotPrivileged";
    case MediusDBError: return "MediusDBError";
    case MediusDMEError: return "MediusDMEError";
    case MediusExceedsMaxWorlds: return "MediusExceedsMaxWorlds";
    case MediusRequestDenied: return "MediusRequestDenied";
    case MediusSetGameListFilterFailed: return "MediusSetGameListFilterFailed";
    case MediusClearGameListFilterFailed: return "MediusClearGameListFilterFailed";
    case MediusGetGameListFilterFailed: return "MediusGetGameListFilterFailed";
    case MediusNumFiltersAtMax: return "MediusNumFiltersAtMax";
    case MediusFilterNotFound: return "MediusFilterNotFound";
    case MediusInvalidRequestMsg: return "MediusInvalidRequestMsg";
    case MediusInvalidPassword: return "MediusInvalidPassword";
    case MediusGameNotFound: return "MediusGameNotFound";
    case MediusChannelNotFound: return "MediusChannelNotFound";
    case MediusGameNameExists: return "MediusGameNameExists";
    case MediusChannelNameExists: return "MediusChannelNameExists";
    case MediusGameNameNotFound: return "MediusGameNameNotFound";
    case MediusPlayerBanned: return "MediusPlayerBanned";
    case MediusClanNotFound: return "MediusClanNotFound";
    case MediusClanNameInUse: return "MediusClanNameInUse";
    case MediusSessionKeyInvalid: return "MediusSessionKeyInvalid";
    case MediusTextStringInvalid: return "MediusTextStringInvalid";
    case MediusFilterFailed: return "MediusFilterFailed";
    case MediusFail: return "MediusFail";
    case MediusSuccess: return "MediusSuccess";
    case MediusNoResult: return "MediusNoResult";
    case MediusRequestAccepted: return "MediusRequestAccepted";
    case MediusWorldCreatedSizeReduced: return "MediusWorldCreatedSizeReduced";
    case MediusPass: return "MediusPass";
    default: return "UNKNOWN MEDIUSCALLBACKSTATUS";
    }
}

/* 0x003af470 (344 B) name of a MediusErrorCode */
char *MediusErrorName(int error)
{
    switch (error) {
    case MediusErrorNone: return "MediusErrorNone";
    case MediusErrorInitializing: return "MediusErrorInitializing";
    case MediusErrorConnecting: return "MediusErrorConnecting";
    case MediusErrorDisconnecting: return "MediusErrorDisconnecting";
    case MediusErrorClosing: return "MediusErrorClosing";
    case MediusErrorSendingMessage: return "MediusErrorSendingMessage";
    case MediusErrorFileNotFound: return "MediusErrorFileNotFound";
    case MediusErrorDeviceNotFound: return "MediusErrorDeviceNotFound";
    case MediusErrorDirectoryNotFound: return "MediusErrorDirectoryNotFound";
    case MediusErrorGeneral: return "MediusErrorGeneral";
    case MediusErrorSessionInactive: return "MediusErrorSessionInactive";
    case MediusErrorItemNotFound: return "MediusErrorItemNotFound";
    case MediusErrorItemAlreadyExists: return "MediusErrorItemAlreadyExists";
    case MediusWorldCreatedSizeReduced: return "MediusWorldCreatedSizeReduced";
    case MediusErrorNoResult: return "MediusErrorNoResult";
    case MediusErrorNotInitialized: return "MediusErrorNotInitialized";
    case MediusErrorNotConnected: return "MediusErrorNotConnected";
    case MediusErrorAlreadyConnected: return "MediusErrorAlreadyConnected";
    default: return "UNKNOWN MEDIUSERRORCODE";
    }
}

/* 0x003af5c8 (200 B) */
void MediusFillConnectInfo(ConnectInfo *info, char *sessionKey, char *host, int port, int worldID)
{
    info->type = 1;
    info->worldID = worldID;
    if (sessionKey != 0) strncpy(info->sessionKey, sessionKey, strlen(sessionKey) + 1);
    else info->sessionKey[0] = 0;
    memset(info->serverKey, 0, sizeof(info->serverKey));
    info->accessKey[0] = 0;
    info->addressList.address[0].type = 1;
    strncpy(info->addressList.address[0].name, host, strlen(host) + 1);
    info->addressList.address[0].port = port;
    info->addressList.address[1].type = 0;
    info->addressList.address[1].name[0] = 0;
    info->addressList.address[1].port = 0;
}

/* 0x003af690 (160 B) */
int MediusTotalUsers(TotalUsersRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onTotalUsersResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeTotalUsersRequest, sizeof(TotalUsersRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003af730 (160 B) */
int MediusTotalGames(TotalGamesRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onTotalGamesResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeTotalGamesRequest, sizeof(TotalGamesRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003af7d0 (160 B) */
int MediusUniverseList(UniverseListRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onUniverseListResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeUniverseListRequest, sizeof(UniverseListRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}

/* 0x003af870 (160 B) */
int MediusTotalRankings(TotalRankingsRequest *message, Callback callback)
{
    MediusTerminateString(message->messageID, sizeof(message->messageID));
    MediusTerminateString(message->sessionKey, sizeof(message->sessionKey));
    if (g_mediusInitialized != 1) return MediusErrorNotInitialized;
    if (g_mediusConnection < 0) return MediusErrorNotConnected;
    g_onTotalRankingsResponse = callback;
    if (SendMessage(SEND_RELIABLE, g_mediusConnection, LOBBY_SERVER, 1, g_typeTotalRankingsRequest, sizeof(TotalRankingsRequest), message) != 0) return MediusErrorSendingMessage;
    return 0;
}
