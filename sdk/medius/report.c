// cc: 2.96 -O2 -G0
/* Medius Game Communication Library (MGCL) 1.41.0018: a game which serves others reports itself to the server of Medius. */
#include "report.h"

int GetOutsideIp(char *ip); /* 0x00396cd0 */
int GetRtTime(int *time); /* 0x003973d0 */
int SendMessage(char flags, unsigned int connection, int to, unsigned int msgClass, unsigned int type, int size, void *message); /* 0x00398010 */
int InitInitParams(DmeInitParams *params); /* 0x00399490 */
int Init(DmeInitParams *params, DmeInitResult *result); /* 0x003994d8 */
int InitConnectParams(DmeConnectParams *params); /* 0x0039a040 */
int Connect(DmeConnectParams *params, DmeResult *result); /* 0x0039a0a0 */
int InitNatParams(DmeNatParams *params); /* 0x0039acc8 */
int RequestNat(DmeNatParams *params, DmeResult *result); /* 0x0039ad08 */
int InitPeerParams(DmePeerParams *params); /* 0x0039ae38 */
int AcceptPeer(DmePeerParams *params, DmeResult *result); /* 0x0039ae78 */
int UpdateNetwork(void); /* 0x0039e778 */
int Disconnect(unsigned int connection); /* 0x0039ea30 */
int Shutdown(void); /* 0x0039ec40 */
int MsgTypeBegin(void); /* 0x003a5440 */
int MsgTypeAddField(void *base, void *field, int size, int count); /* 0x003a5468 */
int MsgTypeEnd(int *type, int msgClass, void *handler); /* 0x003a5998 */
int sprintf(char *, const char *, ...); /* 0x0036f400 */

#define SEND_RELIABLE 64
#define REPORT_SERVER 0xffff

enum {
    MGCL_ERROR_CONNECT = -2, MGCL_ERROR_DISCONNECT = -3, MGCL_ERROR_SEND = -5, MGCL_ERROR_INITIALIZE = -6, MGCL_ERROR_CLOSE = -7,
    MGCL_ERROR_UPDATE = -8, MGCL_ERROR_NOT_INITIALIZED = -12, MGCL_ERROR_BAD_ARGUMENT = -13, MGCL_ERROR_NAT = -14
};

/* state of the search of our address */
enum { NAT_NONE, NAT_READY, NAT_SEND_FAILED, NAT_FAILED, NAT_WAITING };
enum { PENDING_AUTHENTICATION = 0 };
/* who serves the game */
enum { SERVER_CLIENT_SERVER, SERVER_PEER_TO_PEER, SERVER_PEER_TO_PEER_ALONE };

typedef void (*ConnectCallback)(int connection, int error);
typedef int (*JoinCallback)(int connection, int context, int from, void *message);

typedef struct {
    int allocator;
    int startNetwork;
    Callback onCreateGame;
    JoinCallback onJoinGame;
    Callback onEndGame;
    Callback onWorldStatus;
    int maxClients;
    int appId;
} MgclInitParams;

typedef struct {
    ConnectInfo info;
    ConnectCallback onConnect;
} MgclConnectParams;

extern int g_typeServerReport; /* 0x0041d468 */
extern int g_typeServerAuthenticationRequest; /* 0x0041d46c */
extern int g_typeServerAuthenticationResponse; /* 0x0041d470 */
extern int g_typeServerSessionBeginRequest; /* 0x0041d474 */
extern int g_typeServerSessionBeginResponse; /* 0x0041d478 */
extern int g_typeServerSessionEndRequest; /* 0x0041d47c */
extern int g_typeServerSessionEndResponse; /* 0x0041d480 */
extern int g_typeServerCreateGameRequest; /* 0x0041d484 */
extern int g_typeServerCreateGameResponse; /* 0x0041d488 */
extern int g_typeServerJoinGameRequest; /* 0x0041d48c */
extern int g_typeServerJoinGameResponse; /* 0x0041d490 */
extern int g_typeServerEndGameRequest; /* 0x0041d494 */
extern int g_typeServerEndGameResponse; /* 0x0041d498 */
extern int g_typeServerWorldStatusRequest; /* 0x0041d49c */
extern int g_typeServerWorldStatusResponse; /* 0x0041d4a0 */
extern int g_typeServerCreateGameOnMeRequest; /* 0x0041d4a4 */
extern int g_typeServerCreateGameOnMeResponse; /* 0x0041d4a8 */
extern int g_typeServerEndGameOnMeRequest; /* 0x0041d4ac */
extern int g_typeServerEndGameOnMeResponse; /* 0x0041d4b0 */
extern int g_typeServerWorldReportOnMe; /* 0x0041d4b4 */
extern int g_typeServerMoveGameOnMeRequest; /* 0x0041d4b8 */
extern int g_typeServerMoveGameOnMeResponse; /* 0x0041d4bc */
extern int g_reportConnection; /* 0x0041d4c0 */
extern Callback g_onAuthentication; /* 0x0041d4c4 */
extern Callback g_onSessionBegin; /* 0x0041d4c8 */
extern Callback g_onSessionEnd; /* 0x0041d4cc */
extern Callback g_onCreateGame; /* 0x0041d4d0 */
extern JoinCallback g_onJoinGame; /* 0x0041d4d4 */
extern Callback g_onEndGame; /* 0x0041d4d8 */
extern Callback g_onWorldStatus; /* 0x0041d4dc */
extern Callback g_onCreateGameOnMe; /* 0x0041d4e0 */
extern Callback g_onEndGameOnMe; /* 0x0041d4e4 */
extern Callback g_onMoveGameOnMe; /* 0x0041d4e8 */
extern int g_reportMaxClients; /* 0x0041d4ec */
extern int g_reportPendingType; /* 0x0041d4f0 */
extern int g_serverType; /* 0x0041d4f4 */
extern int g_reportServerPort; /* 0x0041d4f8 */
extern short g_reportInitialized; /* 0x0041d4fc */
extern int g_startedNetwork; /* 0x0041d500 */
extern ConnectCallback g_reportOnConnect; /* 0x0041d504 */
int g_reportNatState; /* 0x00511630 */
NetAddressList g_reportOurAddress; /* 0x00511638 */
char g_reportSessionKey[20]; /* 0x00511668 */
NetAddress g_reportServerAddress; /* 0x00511680 */
ServerAuthenticationRequest g_pendingAuthentication; /* 0x00511698 */

ConnectCallback ReportGetConnectCallback(void); /* 0x003afd78 */
int GetServerType(void); /* 0x003afd88 */
void SetServerType(int type); /* 0x003afd98 */
int GetServerPort(void); /* 0x003afda8 */
void SetServerPort(int port); /* 0x003afdb8 */
void ReportOnConnect(int connection, int result, int reason, int error); /* 0x003b1f18 */
int ReportTerminateString(char *text, int size); /* 0x003b1fa0 */

/* 0x003af910 (16 B) */
void ReportSetNatState(int state)
{
    g_reportNatState = state;
}

/* 0x003af920 (16 B) */
int ReportGetNatState(void)
{
    return g_reportNatState;
}

/* 0x003af930 (216 B) */
void ReportSetOurAddress(NetAddressList *address)
{
    NetAddressList copy = *address;
    g_reportOurAddress = copy;
}

/* 0x003afa08 (112 B) */
void ReportGetOurAddress(NetAddressList *address)
{
    *address = g_reportOurAddress;
}

/* 0x003afa78 (88 B) */
void ReportOnNatAnswer(NatAnswer *answer)
{
    if (answer->failed != 0) {
        ReportSetNatState(NAT_FAILED);
    } else if (answer->found == 0) {
        ReportSetNatState(NAT_FAILED);
    } else {
        ReportSetOurAddress(&answer->address);
        ReportSetNatState(NAT_READY);
    }
}

/* 0x003afad0 (224 B) keeps the message to send when our address is known */
void ReportSetPending(int type, void *message)
{
    g_reportPendingType = type;
    switch (type) {
    case PENDING_AUTHENTICATION:
        memcpy(&g_pendingAuthentication, message, sizeof(ServerAuthenticationRequest));
        break;
    }
}

/* 0x003afbb0 (224 B) */
void ReportGetPending(void *message)
{
    switch (g_reportPendingType) {
    case PENDING_AUTHENTICATION:
        memcpy(message, &g_pendingAuthentication, sizeof(ServerAuthenticationRequest));
        break;
    }
}

/* 0x003afc90 (16 B) */
void ReportGetPendingType(int *type)
{
    *type = g_reportPendingType;
}

/* 0x003afca0 (200 B) */
int ReportSendPending(void)
{
    ServerAuthenticationRequest message;
    int type;
    int err = 0;

    if (ReportGetNatState() == NAT_READY) {
        ReportSetNatState(NAT_NONE);
        ReportGetPendingType(&type);
        switch (type) {
        case PENDING_AUTHENTICATION:
            ReportGetPending(&message);
            ReportGetOurAddress(&message.addressList);
            err = SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerAuthenticationRequest, sizeof(ServerAuthenticationRequest), &message);
            break;
        }
        if (err != 0) return MGCL_ERROR_SEND;
    } else if (ReportGetNatState() == NAT_FAILED) {
        return MGCL_ERROR_NAT;
    } else if (ReportGetNatState() == NAT_SEND_FAILED) {
        return MGCL_ERROR_SEND;
    }
    return 0;
}

/* 0x003afd68 (16 B) */
void ReportSetConnectCallback(ConnectCallback callback)
{
    g_reportOnConnect = callback;
}

/* 0x003afd78 (16 B) */
ConnectCallback ReportGetConnectCallback(void)
{
    return g_reportOnConnect;
}

/* 0x003afd88 (16 B) */
int GetServerType(void)
{
    return g_serverType;
}

/* 0x003afd98 (16 B) */
void SetServerType(int type)
{
    g_serverType = type;
}

/* 0x003afda8 (16 B) */
int GetServerPort(void)
{
    return g_reportServerPort;
}

/* 0x003afdb8 (16 B) */
void SetServerPort(int port)
{
    g_reportServerPort = port;
}

/* 0x003afdc8 (56 B) */
void GetSessionKey(char *key)
{
    if (key != 0) strncpy(key, g_reportSessionKey, SESSION_KEY_SIZE);
}

/* 0x003afe00 (56 B) */
void SetSessionKey(char *key)
{
    if (key != 0) strncpy(g_reportSessionKey, key, SESSION_KEY_SIZE);
}

/* 0x003afe38 (64 B) */
void ReportGetServerAddress(NetAddress *address)
{
    *address = g_reportServerAddress;
}

/* 0x003afe78 (120 B) */
void ReportSetServerAddress(NetAddress *address)
{
    NetAddress copy = *address;
    g_reportServerAddress = copy;
}

/* 0x003afef0 (48 B) */
int OnServerCreateGameRequest(int connection, int context, int from, ServerCreateGameRequest *message)
{
    if (g_onCreateGame) g_onCreateGame(connection, context, from, message);
    return sizeof(ServerCreateGameRequest);
}

/* 0x003aff20 (48 B) */
int OnServerCreateGameOnMeResponse(int connection, int context, int from, ServerCreateGameOnMeResponse *message)
{
    if (g_onCreateGameOnMe) g_onCreateGameOnMe(connection, context, from, message);
    return sizeof(ServerCreateGameOnMeResponse);
}

/* 0x003aff50 (48 B) */
int OnServerEndGameOnMeResponse(int connection, int context, int from, ServerEndGameOnMeResponse *message)
{
    if (g_onEndGameOnMe) g_onEndGameOnMe(connection, context, from, message);
    return sizeof(ServerEndGameOnMeResponse);
}

/* 0x003aff80 (48 B) */
int OnServerWorldStatusRequest(int connection, int context, int from, ServerWorldStatusRequest *message)
{
    if (g_onWorldStatus) g_onWorldStatus(connection, context, from, message);
    return sizeof(ServerWorldStatusRequest);
}

/* 0x003affb0 (200 B) a player joins: opens the way to its address, if the game does not refuse */
int OnServerJoinGameRequest(int connection, int context, int from, ServerJoinGameRequest *message)
{
    DmePeerParams open;
    DmeResult result;
    int refused = 0;

    if (g_onJoinGame) refused = g_onJoinGame(connection, context, from, message);
    if (refused == 0) {
        if (message->connectInfo.type == 2) {
            InitPeerParams(&open);
            open.address = message->connectInfo.addressList;
            AcceptPeer(&open, &result);
        }
    }
    return sizeof(ServerJoinGameRequest);
}

/* 0x003b0078 (48 B) */
int OnServerEndGameRequest(int connection, int context, int from, ServerEndGameRequest *message)
{
    if (g_onEndGame) g_onEndGame(connection, context, from, message);
    return sizeof(ServerEndGameRequest);
}

/* 0x003b00a8 (48 B) */
int OnServerAuthenticationResponse(int connection, int context, int from, ServerAuthenticationResponse *message)
{
    if (g_onAuthentication) g_onAuthentication(connection, context, from, message);
    return sizeof(ServerAuthenticationResponse);
}

/* 0x003b00d8 (136 B) */
int OnServerSessionBeginResponse(int connection, int context, int from, ServerSessionBeginResponse *message)
{
    if (message->confirmation == 0) {
        SetSessionKey(message->connectInfo.sessionKey);
        ReportSetServerAddress(&message->connectInfo.addressList.address[0]);
    }
    if (g_onSessionBegin) g_onSessionBegin(connection, context, from, message);
    return sizeof(ServerSessionBeginResponse);
}

/* 0x003b0160 (48 B) */
int OnServerSessionEndResponse(int connection, int context, int from, ServerSessionEndResponse *message)
{
    if (g_onSessionEnd) g_onSessionEnd(connection, context, from, message);
    return sizeof(ServerSessionEndResponse);
}

/* 0x003b0190 (48 B) */
int OnServerMoveGameOnMeResponse(int connection, int context, int from, ServerMoveGameOnMeResponse *message)
{
    if (g_onMoveGameOnMe) g_onMoveGameOnMe(connection, context, from, message);
    return sizeof(ServerMoveGameOnMeResponse);
}

/* 0x003b01c0 (312 B) */
int MGCLServerAuthenticate(ServerAuthenticationRequest *message, Callback callback)
{
    DmeNatParams request;
    DmeResult result;
    int err;

    ReportTerminateString(message->messageID, sizeof(message->messageID));
    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    g_onAuthentication = callback;
    if (GetServerType() == SERVER_PEER_TO_PEER || GetServerType() == SERVER_PEER_TO_PEER_ALONE) {
        if (InitNatParams(&request) != 0) return MGCL_ERROR_SEND;
        ReportGetServerAddress(&request.server);
        request.callback = (void (*)(void *))ReportOnNatAnswer;
        ReportSetNatState(NAT_WAITING);
        ReportSetPending(PENDING_AUTHENTICATION, message);
        if (RequestNat(&request, &result) != 0) {
            ReportSetNatState(NAT_NONE);
            return MGCL_ERROR_SEND;
        }
        return 0;
    } else if (GetServerType() == SERVER_CLIENT_SERVER) {
        message->addressList.address[0].type = 1;
        GetOutsideIp(message->addressList.address[0].name);
        message->addressList.address[0].port = GetServerPort();
        message->addressList.address[1].type = 0;
    } else {
        return MGCL_ERROR_BAD_ARGUMENT;
    }
    err = SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerAuthenticationRequest, sizeof(ServerAuthenticationRequest), message);
    if (err != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b02f8 (240 B) */
int MGCLSessionBegin(ServerSessionBeginRequest *message, Callback callback)
{
    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    g_onSessionBegin = callback;
    SetServerType(message->serverType);
    if (message->serverType == SERVER_CLIENT_SERVER) SetServerPort(message->port);
    else message->port = 0;
    if (strcmp(message->serverVersion, "") == 0 || message->serverVersion == 0) strncpy(message->serverVersion, "1.41.0018", 16);
    ReportTerminateString(message->messageID, sizeof(message->messageID));
    ReportTerminateString(message->serverVersion, sizeof(message->serverVersion));
    if (SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerSessionBeginRequest, sizeof(ServerSessionBeginRequest), message) != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b03e8 (136 B) */
int MGCLSessionEnd(ServerSessionEndRequest *message, Callback callback)
{
    ReportTerminateString(message->messageID, sizeof(message->messageID));
    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    g_onSessionEnd = callback;
    if (SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerSessionEndRequest, sizeof(ServerSessionEndRequest), message) != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b0470 (96 B) to call often */
int MGCLUpdate(void)
{
    int err;

    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    err = ReportSendPending();
    if (err != 0) return err;
    err = UpdateNetwork();
    if (err != 0) {
        printf("Error Network I/O --- DME Error %d.\n", err);
        return MGCL_ERROR_UPDATE;
    }
    return 0;
}

/* 0x003b04d0 (120 B) */
int MGCLClose(void)
{
    int err = 0;

    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    if (g_startedNetwork == 1) err = Shutdown();
    if (err == 0) {
        g_reportInitialized = 0;
        return 0;
    }
    printf("Error closing Report Library --- DME Error %d.\n", err);
    return MGCL_ERROR_CLOSE;
}

/* 0x003b0548 (448 B) */
int MGCLConnect(MgclConnectParams *params, int *result)
{
    DmeConnectParams connect;
    DmeResult answer;
    int err;

    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    InitConnectParams(&connect);
    connect.info = params->info;
    connect.maxClients = g_reportMaxClients;
    if (params->onConnect != 0) {
        ReportSetConnectCallback(params->onConnect);
        connect.onConnect = ReportOnConnect;
    } else {
        ReportSetConnectCallback(0);
    }
    err = Connect(&connect, &answer);
    if (err != 0) {
        printf("Error connecting to Medius Server at IP= %s Port= %d World= %d --- DME Error %d.\n",
               params->info.addressList.address[0].name, params->info.addressList.address[0].port, params->info.worldID, err);
        *result = MGCL_ERROR_CONNECT;
        return MGCL_ERROR_CONNECT;
    }
    if (params->onConnect == 0) {
        g_reportConnection = answer.connection;
        *result = 0;
    }
    return 0;
}

/* 0x003b0708 (104 B) */
int MGCLDisconnect(void)
{
    int err;

    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    err = Disconnect(g_reportConnection);
    g_reportConnection = -1;
    if (err != 0) {
        printf("Error Disconnecting from Medius Server --- DME Error %d.\n", err);
        return MGCL_ERROR_DISCONNECT;
    }
    return 0;
}

/* 0x003b0770 (3864 B) starts the library, and describes its messages */
int MGCLInitialize(MgclInitParams *params, int *result)
{
    ServerReport serverReport;
    ServerAuthenticationRequest serverAuthenticationRequest;
    ServerAuthenticationResponse serverAuthenticationResponse;
    ServerSessionBeginRequest serverSessionBeginRequest;
    ServerSessionBeginResponse serverSessionBeginResponse;
    ServerSessionEndRequest serverSessionEndRequest;
    ServerSessionEndResponse serverSessionEndResponse;
    ServerCreateGameRequest serverCreateGameRequest;
    ServerCreateGameResponse serverCreateGameResponse;
    ServerJoinGameRequest serverJoinGameRequest;
    ServerJoinGameResponse serverJoinGameResponse;
    ServerEndGameRequest serverEndGameRequest;
    ServerEndGameResponse serverEndGameResponse;
    ServerWorldStatusRequest serverWorldStatusRequest;
    ServerWorldStatusResponse serverWorldStatusResponse;
    ServerCreateGameOnMeRequest serverCreateGameOnMeRequest;
    ServerCreateGameOnMeResponse serverCreateGameOnMeResponse;
    ServerEndGameOnMeRequest serverEndGameOnMeRequest;
    ServerEndGameOnMeResponse serverEndGameOnMeResponse;
    ServerWorldReportOnMe serverWorldReportOnMe;
    ServerMoveGameOnMeRequest serverMoveGameOnMeRequest;
    ServerMoveGameOnMeResponse serverMoveGameOnMeResponse;
    DmeInitParams init;
    DmeInitResult initResult;
    int err = 0;
    int netErr = 0;

    if (g_reportInitialized == 1) {
        *result = MGCL_ERROR_INITIALIZE;
        return MGCL_ERROR_INITIALIZE;
    }
    InitInitParams(&init);
    init.allocator = params->allocator;
    g_reportMaxClients = params->maxClients;
    init.appId = params->appId;
    if (params->startNetwork == 1) {
        g_startedNetwork = 1;
        netErr = Init(&init, &initResult);
    } else {
        g_startedNetwork = 0;
    }
    ReportSetNatState(NAT_NONE);
    if (netErr == 0) {
        MsgTypeBegin();
        FIELD(serverReport, sessionKey, 17, 17);
        FIELD(serverReport, maxWorlds, 2, 1);
        FIELD(serverReport, maxPlayersPerWorld, 2, 1);
        FIELD(serverReport, activeWorldCount, 2, 1);
        FIELD(serverReport, totalActivePlayers, 2, 1);
        FIELD(serverReport, alertLevel, 4, 1);
        MsgTypeEnd(&g_typeServerReport, 3, 0);

        MsgTypeBegin();
        FIELD(serverAuthenticationRequest, messageID, 1, 21);
        FIELD(serverAuthenticationRequest, trustLevel, 4, 1);
        FIELD(serverAuthenticationRequest, addressList.address[0].type, 4, 1);
        FIELD(serverAuthenticationRequest, addressList.address[0].name, 16, 16);
        FIELD(serverAuthenticationRequest, addressList.address[0].port, 4, 1);
        FIELD(serverAuthenticationRequest, addressList.address[1].type, 4, 1);
        FIELD(serverAuthenticationRequest, addressList.address[1].name, 16, 16);
        FIELD(serverAuthenticationRequest, addressList.address[1].port, 4, 1);
        MsgTypeEnd(&g_typeServerAuthenticationRequest, 3, 0);

        MsgTypeBegin();
        FIELD(serverAuthenticationResponse, messageID, 1, 21);
        FIELD(serverAuthenticationResponse, connectInfo.type, 4, 1);
        FIELD(serverAuthenticationResponse, connectInfo.addressList.address[0].type, 4, 1);
        FIELD(serverAuthenticationResponse, connectInfo.addressList.address[0].name, 16, 16);
        FIELD(serverAuthenticationResponse, connectInfo.addressList.address[0].port, 4, 1);
        FIELD(serverAuthenticationResponse, connectInfo.addressList.address[1].type, 4, 1);
        FIELD(serverAuthenticationResponse, connectInfo.addressList.address[1].name, 16, 16);
        FIELD(serverAuthenticationResponse, connectInfo.addressList.address[1].port, 4, 1);
        FIELD(serverAuthenticationResponse, connectInfo.worldID, 4, 1);
        FIELD(serverAuthenticationResponse, connectInfo.serverKey, 4, 16);
        FIELD(serverAuthenticationResponse, connectInfo.sessionKey, 1, 17);
        FIELD(serverAuthenticationResponse, connectInfo.accessKey, 1, 17);
        FIELD(serverAuthenticationResponse, confirmation, 1, 1);
        MsgTypeEnd(&g_typeServerAuthenticationResponse, 3, OnServerAuthenticationResponse);

        MsgTypeBegin();
        FIELD(serverSessionBeginRequest, messageID, 1, 21);
        FIELD(serverSessionBeginRequest, locationID, 4, 1);
        FIELD(serverSessionBeginRequest, applicationID, 4, 1);
        FIELD(serverSessionBeginRequest, serverType, 4, 1);
        FIELD(serverSessionBeginRequest, serverVersion, 1, 16);
        FIELD(serverSessionBeginRequest, port, 4, 1);
        MsgTypeEnd(&g_typeServerSessionBeginRequest, 3, 0);

        MsgTypeBegin();
        FIELD(serverSessionBeginResponse, messageID, 1, 21);
        FIELD(serverSessionBeginResponse, connectInfo.type, 4, 1);
        FIELD(serverSessionBeginResponse, connectInfo.addressList.address[0].type, 4, 1);
        FIELD(serverSessionBeginResponse, connectInfo.addressList.address[0].name, 16, 16);
        FIELD(serverSessionBeginResponse, connectInfo.addressList.address[0].port, 4, 1);
        FIELD(serverSessionBeginResponse, connectInfo.addressList.address[1].type, 4, 1);
        FIELD(serverSessionBeginResponse, connectInfo.addressList.address[1].name, 16, 16);
        FIELD(serverSessionBeginResponse, connectInfo.addressList.address[1].port, 4, 1);
        FIELD(serverSessionBeginResponse, connectInfo.worldID, 4, 1);
        FIELD(serverSessionBeginResponse, connectInfo.serverKey, 4, 16);
        FIELD(serverSessionBeginResponse, connectInfo.sessionKey, 1, 17);
        FIELD(serverSessionBeginResponse, connectInfo.accessKey, 1, 17);
        FIELD(serverSessionBeginResponse, confirmation, 1, 1);
        MsgTypeEnd(&g_typeServerSessionBeginResponse, 3, OnServerSessionBeginResponse);

        MsgTypeBegin();
        FIELD(serverSessionEndRequest, messageID, 1, 21);
        MsgTypeEnd(&g_typeServerSessionEndRequest, 3, 0);

        MsgTypeBegin();
        FIELD(serverSessionEndResponse, messageID, 1, 21);
        FIELD(serverSessionEndResponse, confirmation, 1, 1);
        MsgTypeEnd(&g_typeServerSessionEndResponse, 3, OnServerSessionEndResponse);

        MsgTypeBegin();
        FIELD(serverCreateGameRequest, messageID, 1, 21);
        FIELD(serverCreateGameRequest, applicationID, 4, 1);
        FIELD(serverCreateGameRequest, maxPlayers, 4, 1);
        MsgTypeEnd(&g_typeServerCreateGameRequest, 3, OnServerCreateGameRequest);

        MsgTypeBegin();
        FIELD(serverCreateGameResponse, messageID, 1, 21);
        FIELD(serverCreateGameResponse, confirmation, 1, 1);
        FIELD(serverCreateGameResponse, worldID, 4, 1);
        MsgTypeEnd(&g_typeServerCreateGameResponse, 3, 0);

        MsgTypeBegin();
        FIELD(serverJoinGameRequest, messageID, 1, 21);
        FIELD(serverJoinGameRequest, connectInfo.type, 4, 1);
        FIELD(serverJoinGameRequest, connectInfo.addressList.address[0].type, 4, 1);
        FIELD(serverJoinGameRequest, connectInfo.addressList.address[0].name, 16, 16);
        FIELD(serverJoinGameRequest, connectInfo.addressList.address[0].port, 4, 1);
        FIELD(serverJoinGameRequest, connectInfo.addressList.address[1].type, 4, 1);
        FIELD(serverJoinGameRequest, connectInfo.addressList.address[1].name, 16, 16);
        FIELD(serverJoinGameRequest, connectInfo.addressList.address[1].port, 4, 1);
        FIELD(serverJoinGameRequest, connectInfo.worldID, 4, 1);
        FIELD(serverJoinGameRequest, connectInfo.serverKey, 4, 16);
        FIELD(serverJoinGameRequest, connectInfo.sessionKey, 1, 17);
        FIELD(serverJoinGameRequest, connectInfo.accessKey, 1, 17);
        MsgTypeEnd(&g_typeServerJoinGameRequest, 3, OnServerJoinGameRequest);

        MsgTypeBegin();
        FIELD(serverJoinGameResponse, messageID, 1, 21);
        FIELD(serverJoinGameResponse, confirmation, 1, 1);
        FIELD(serverJoinGameResponse, accessKey, 1, 17);
        FIELD(serverJoinGameResponse, serverKey, 4, 16);
        MsgTypeEnd(&g_typeServerJoinGameResponse, 3, 0);

        MsgTypeBegin();
        FIELD(serverEndGameRequest, messageID, 1, 21);
        FIELD(serverEndGameRequest, worldID, 4, 1);
        FIELD(serverEndGameRequest, brutal, 1, 1);
        MsgTypeEnd(&g_typeServerEndGameRequest, 3, OnServerEndGameRequest);

        MsgTypeBegin();
        FIELD(serverEndGameResponse, messageID, 1, 21);
        FIELD(serverEndGameResponse, confirmation, 1, 1);
        MsgTypeEnd(&g_typeServerEndGameResponse, 3, 0);

        MsgTypeBegin();
        FIELD(serverWorldStatusRequest, messageID, 1, 21);
        FIELD(serverWorldStatusRequest, worldID, 4, 1);
        MsgTypeEnd(&g_typeServerWorldStatusRequest, 3, OnServerWorldStatusRequest);

        MsgTypeBegin();
        FIELD(serverWorldStatusResponse, messageID, 1, 21);
        FIELD(serverWorldStatusResponse, applicationID, 4, 1);
        FIELD(serverWorldStatusResponse, maxPlayers, 4, 1);
        FIELD(serverWorldStatusResponse, playerCount, 4, 1);
        FIELD(serverWorldStatusResponse, confirmation, 1, 1);
        MsgTypeEnd(&g_typeServerWorldStatusRequest, 3, OnServerWorldStatusRequest);     /* [sic] the type before is lost */

        MsgTypeBegin();
        FIELD(serverCreateGameOnMeRequest, messageID, 1, 21);
        FIELD(serverCreateGameOnMeRequest, gameName, 1, 64);
        FIELD(serverCreateGameOnMeRequest, gameStats, 1, 256);
        FIELD(serverCreateGameOnMeRequest, gamePassword, 32, 32);
        FIELD(serverCreateGameOnMeRequest, applicationID, 4, 1);
        FIELD(serverCreateGameOnMeRequest, minPlayers, 4, 1);
        FIELD(serverCreateGameOnMeRequest, maxPlayers, 4, 1);
        FIELD(serverCreateGameOnMeRequest, gameLevel, 4, 1);
        FIELD(serverCreateGameOnMeRequest, playerSkill, 4, 1);
        FIELD(serverCreateGameOnMeRequest, rulesSet, 4, 1);
        FIELD(serverCreateGameOnMeRequest, genericField1, 4, 1);
        FIELD(serverCreateGameOnMeRequest, genericField2, 4, 1);
        FIELD(serverCreateGameOnMeRequest, genericField3, 4, 1);
        FIELD(serverCreateGameOnMeRequest, hostType, 4, 1);
        FIELD(serverCreateGameOnMeRequest, addressList.address[0].type, 4, 1);
        FIELD(serverCreateGameOnMeRequest, addressList.address[0].name, 16, 16);
        FIELD(serverCreateGameOnMeRequest, addressList.address[0].port, 4, 1);
        FIELD(serverCreateGameOnMeRequest, addressList.address[1].type, 4, 1);
        FIELD(serverCreateGameOnMeRequest, addressList.address[1].name, 16, 16);
        FIELD(serverCreateGameOnMeRequest, addressList.address[1].port, 4, 1);
        FIELD(serverCreateGameOnMeRequest, worldID, 4, 1);
        MsgTypeEnd(&g_typeServerCreateGameOnMeRequest, 3, 0);

        MsgTypeBegin();
        FIELD(serverCreateGameOnMeResponse, messageID, 1, 21);
        FIELD(serverCreateGameOnMeResponse, confirmation, 1, 1);
        FIELD(serverCreateGameOnMeResponse, worldID, 4, 1);
        MsgTypeEnd(&g_typeServerCreateGameOnMeResponse, 3, OnServerCreateGameOnMeResponse);

        MsgTypeBegin();
        FIELD(serverEndGameOnMeRequest, messageID, 1, 21);
        FIELD(serverEndGameOnMeRequest, worldID, 4, 1);
        MsgTypeEnd(&g_typeServerEndGameOnMeRequest, 3, 0);

        MsgTypeBegin();
        FIELD(serverEndGameOnMeResponse, messageID, 1, 21);
        FIELD(serverEndGameOnMeResponse, confirmation, 1, 1);
        MsgTypeEnd(&g_typeServerEndGameOnMeResponse, 3, OnServerEndGameOnMeResponse);

        MsgTypeBegin();
        FIELD(serverWorldReportOnMe, messageID, 1, 21);
        FIELD(serverWorldReportOnMe, gameName, 1, 64);
        FIELD(serverWorldReportOnMe, gameStats, 1, 256);
        FIELD(serverWorldReportOnMe, gamePassword, 32, 32);
        FIELD(serverWorldReportOnMe, applicationID, 4, 1);
        FIELD(serverWorldReportOnMe, minPlayers, 4, 1);
        FIELD(serverWorldReportOnMe, maxPlayers, 4, 1);
        FIELD(serverWorldReportOnMe, gameLevel, 4, 1);
        FIELD(serverWorldReportOnMe, playerSkill, 4, 1);
        FIELD(serverWorldReportOnMe, rulesSet, 4, 1);
        FIELD(serverWorldReportOnMe, genericField1, 4, 1);
        FIELD(serverWorldReportOnMe, genericField2, 4, 1);
        FIELD(serverWorldReportOnMe, genericField3, 4, 1);
        FIELD(serverWorldReportOnMe, playerCount, 4, 1);
        FIELD(serverWorldReportOnMe, worldStatus, 4, 1);
        FIELD(serverWorldReportOnMe, worldID, 4, 1);
        MsgTypeEnd(&g_typeServerWorldReportOnMe, 3, 0);

        MsgTypeBegin();
        FIELD(serverMoveGameOnMeRequest, messageID, 1, 21);
        FIELD(serverMoveGameOnMeRequest, currentWorldID, 4, 1);
        FIELD(serverMoveGameOnMeRequest, newWorldID, 4, 1);
        FIELD(serverMoveGameOnMeRequest, addressList.address[0].type, 4, 1);
        FIELD(serverMoveGameOnMeRequest, addressList.address[0].name, 16, 16);
        FIELD(serverMoveGameOnMeRequest, addressList.address[0].port, 4, 1);
        FIELD(serverMoveGameOnMeRequest, addressList.address[1].type, 4, 1);
        FIELD(serverMoveGameOnMeRequest, addressList.address[1].name, 16, 16);
        FIELD(serverMoveGameOnMeRequest, addressList.address[1].port, 4, 1);
        MsgTypeEnd(&g_typeServerMoveGameOnMeRequest, 3, 0);

        MsgTypeBegin();
        FIELD(serverMoveGameOnMeResponse, messageID, 1, 21);
        FIELD(serverMoveGameOnMeResponse, confirmation, 1, 1);
        FIELD(serverMoveGameOnMeResponse, worldID, 4, 1);
        err = MsgTypeEnd(&g_typeServerMoveGameOnMeResponse, 3, OnServerMoveGameOnMeResponse);
    }
    g_onCreateGame = params->onCreateGame;
    g_onJoinGame = params->onJoinGame;
    g_onEndGame = params->onEndGame;
    g_onWorldStatus = params->onWorldStatus;
    if (err == 0 && netErr == 0) {
        *result = 0;
        g_reportInitialized = 1;
        return 0;
    }
    printf("Error Initializing Medius Communication Library --- DME Error %d.\n", 0);
    *result = MGCL_ERROR_INITIALIZE;
    return MGCL_ERROR_INITIALIZE;
}

/* 0x003b1688 (192 B) */
int MGCLSendServerReport(ServerReport *message)
{
    int err;

    if (message->activeWorldCount < 0) return MGCL_ERROR_NOT_INITIALIZED;
    if (message->maxWorlds < 0) return MGCL_ERROR_NOT_INITIALIZED;
    if (message->totalActivePlayers < 0) return MGCL_ERROR_NOT_INITIALIZED;
    if (message->maxPlayersPerWorld < 0) return MGCL_ERROR_NOT_INITIALIZED;
    if (message->alertLevel < 0 || message->alertLevel > 3) message->alertLevel = 0;
    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    GetSessionKey(message->sessionKey);
    err = SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerReport, sizeof(ServerReport), message);
    if (err != 0) {
        printf("Error sending Server Report --- DME Error %d.\n", err);
        return MGCL_ERROR_SEND;
    }
    return 0;
}

/* 0x003b1748 (32 B) */
int MGCLGetTime(unsigned int *time)
{
    GetRtTime(time);
    return 0;
}

/* 0x003b1768 (208 B) "a.b.c.d" to four bytes */
int MGCLParseAddress(unsigned char *address, char *text)
{
    char copy[16] = "";
    char *p = copy;
    int i = 0;
    char *dot;

    if (text != 0 && address != 0) {
        strncpy(copy, text, sizeof(copy));
        for (; i < 3; i++) {
            dot = strstr(p, ".");
            *dot = 0;
            address[i] = atoi(p);
            p = dot + 1;
        }
        address[3] = atoi(p);
        return 0;
    }
    return MGCL_ERROR_INITIALIZE;
}

/* 0x003b1838 (296 B) when the library was compiled: mm.dd.yyyy.hh.mm.ss */
int MGCLGetBuildTimeStamp(char *stamp)
{
    char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec\0";
    char month[4];
    char *date = "Sep  3 2002";         /* __DATE__ */
    char *time = "11:36:19";            /* __TIME__ */
    int number;

    sprintf(month, "%.3s", date);
    number = (strstr(months, month) - months) / 3 + 1;
    sprintf(stamp, "%.2d.%.2d.%.4s.%.2s.%.2s.%.2s", number, atoi(date + 4), date + 7, time, time + 3, time + 6);
    return 0;
}

/* 0x003b1960 (40 B) */
int MGCLGetVersion(char *version)
{
    strncpy(version, "Medius Game Communication Library Version 1.41.0018", 64);
    return 0;
}

/* 0x003b1988 (96 B) */
int MGCLSendCreateGameResponse(ServerCreateGameResponse *message)
{
    ReportTerminateString(message->messageID, sizeof(message->messageID));
    if (SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerCreateGameResponse, sizeof(ServerCreateGameResponse), message) != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b19e8 (128 B) */
int MGCLSendJoinGameResponse(ServerJoinGameResponse *message)
{
    ReportTerminateString(message->messageID, sizeof(message->messageID));
    ReportTerminateString(message->accessKey, sizeof(message->accessKey));
    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    if (SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerJoinGameResponse, sizeof(ServerJoinGameResponse), message) != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b1a68 (96 B) */
int MGCLSendEndGameResponse(ServerEndGameResponse *message)
{
    ReportTerminateString(message->messageID, sizeof(message->messageID));
    if (SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerEndGameResponse, sizeof(ServerEndGameResponse), message) != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b1ac8 (128 B) */
int MGCLSendWorldStatusResponse(ServerWorldStatusResponse *message)
{
    ReportTerminateString(message->messageID, sizeof(message->messageID));
    if (message->playerCount < 0) return MGCL_ERROR_NOT_INITIALIZED;
    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    if (SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerWorldStatusResponse, sizeof(ServerWorldStatusResponse), message) != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b1b48 (272 B) */
int MGCLCreateGameOnMe(ServerCreateGameOnMeRequest *message, Callback callback)
{
    int err;

    ReportTerminateString(message->messageID, sizeof(message->messageID));
    ReportTerminateString(message->gameName, sizeof(message->gameName));
    ReportTerminateString(message->gamePassword, sizeof(message->gamePassword));
    ReportTerminateString(message->gameStats, sizeof(message->gameStats));
    message->hostType = GetServerType();
    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    if (GetServerType() == SERVER_PEER_TO_PEER || GetServerType() == SERVER_PEER_TO_PEER_ALONE) {
        ReportGetOurAddress(&message->addressList);
    } else if (GetServerType() == SERVER_CLIENT_SERVER) {
        message->addressList.address[0].type = 0;
        message->addressList.address[1].type = 0;
    } else {
        return MGCL_ERROR_BAD_ARGUMENT;
    }
    err = SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerCreateGameOnMeRequest, sizeof(ServerCreateGameOnMeRequest), message);
    g_onCreateGameOnMe = callback;
    if (err != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b1c58 (136 B) */
int MGCLEndGameOnMe(ServerEndGameOnMeRequest *message, Callback callback)
{
    int err;

    ReportTerminateString(message->messageID, sizeof(message->messageID));
    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    err = SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerEndGameOnMeRequest, sizeof(ServerEndGameOnMeRequest), message);
    g_onEndGameOnMe = callback;
    if (err != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b1ce0 (152 B) */
int MGCLSendWorldReportOnMe(ServerWorldReportOnMe *message)
{
    ReportTerminateString(message->messageID, sizeof(message->messageID));
    ReportTerminateString(message->gameName, sizeof(message->gameName));
    ReportTerminateString(message->gamePassword, sizeof(message->gamePassword));
    ReportTerminateString(message->gameStats, sizeof(message->gameStats));
    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    if (SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerWorldReportOnMe, sizeof(ServerWorldReportOnMe), message) != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b1d78 (232 B) */
int MGCLMoveGameOnMe(ServerMoveGameOnMeRequest *message, Callback callback)
{
    int err;

    ReportTerminateString(message->messageID, sizeof(message->messageID));
    if (message->newWorldID < 0) return MGCL_ERROR_BAD_ARGUMENT;
    if (g_reportInitialized != 1) return MGCL_ERROR_NOT_INITIALIZED;
    if (GetServerType() == SERVER_PEER_TO_PEER || GetServerType() == SERVER_PEER_TO_PEER_ALONE) {
        ReportGetOurAddress(&message->addressList);
    } else if (GetServerType() == SERVER_CLIENT_SERVER) {
        message->addressList.address[0].type = 0;
        message->addressList.address[1].type = 0;
    } else {
        return MGCL_ERROR_BAD_ARGUMENT;
    }
    err = SendMessage(SEND_RELIABLE, g_reportConnection, REPORT_SERVER, 3, g_typeServerMoveGameOnMeRequest, sizeof(ServerMoveGameOnMeRequest), message);
    g_onMoveGameOnMe = callback;
    if (err != 0) return MGCL_ERROR_SEND;
    return 0;
}

/* 0x003b1e60 (64 B) */
int MGCLClearConnectParams(MgclConnectParams *params)
{
    if (params == 0) return MGCL_ERROR_BAD_ARGUMENT;
    memset(params, 0, sizeof(MgclConnectParams));
    params->info.type = 0;
    params->onConnect = 0;
    return 0;
}

/* 0x003b1ea0 (120 B) */
int MGCLFillConnectParams(MgclConnectParams *params, char *host, int port, int worldID, ConnectCallback callback)
{
    if (params == 0) return MGCL_ERROR_BAD_ARGUMENT;
    params->info.type = 1;
    params->info.addressList.address[0].type = 1;
    strncpy(params->info.addressList.address[0].name, host, 20);        /* [sic] over the port, which is set after */
    params->info.addressList.address[0].port = port;
    params->info.worldID = worldID;
    if (callback != 0) params->onConnect = callback;
    return 0;
}

/* 0x003b1f18 (136 B) */
void ReportOnConnect(int connection, int result, int reason, int error)
{
    int err;

    if (result == 1) {
        g_reportConnection = connection;
        err = 0;
    } else {
        err = MGCL_ERROR_CONNECT;
        g_reportConnection = connection;
        printf("MGCLConnect Failed - NetErrorCode = %d - Failure Reason %d\n", error, reason);
    }
    if (ReportGetConnectCallback() != 0) ReportGetConnectCallback()(g_reportConnection, err);
}

/* 0x003b1fa0 (40 B) */
int ReportTerminateString(char *text, int size)
{
    if (text == 0) return -1;
    if (size > 0) text[size - 1] = 0;
    else text[0] = 0;
    return 0;
}
