/* network_connections.h - the online and LAN connections and the network
 * UI manager (TU QuadzillaUINetworkManager.cpp, 0x3140a0-0x319b0f), for
 * the curated TUs: QuadzillaUINetworkManager (the UI's network messages
 * and the game lists), QuadzillaNetworkConnection (a lobby server's
 * login, the session heartbeat, the game lists) and its two kinds -
 * MediusNetworkConnection (the Medius lobby: accounts, chat, the game
 * lists) and MGCLNetworkConnection (the hosted game's MGCL session) -
 * and LanNetworkConnection (the LAN games, broadcast and answered).
 * The libraries' calls (Medius, MGCL, libnet) are externs.
 */
#ifndef CURATED_NETWORK_CONNECTIONS_H
#define CURATED_NETWORK_CONNECTIONS_H

#include "curated/game_object.h"        /* GameObject, ContainerList */
#include "curated/psx_network.h"        /* NetTimer */
#include "curated/psx_audio.h"          /* ContainerQueue */

struct LobbyChat;
struct Lock;
struct LanGame;

/* QuadzillaUINetworkManager (vtable 0x45fef0 : GameObject, 0x78 B;
   g_networkUI): the network messages the UI reads, two game lists the
   Medius connection fills; online it asks each peer's value every 10 s */
typedef struct QuadzillaUINetworkManager {
    GameObject  base;               /* +0x00 */
    float       pollTime;           /* +0x30 left before the peers are asked (10 s) */
    u8          pad34[4];
    ContainerList messages;         /* +0x38 NetMessage * (QuadzillaUIEventHandler pops them) */
    ContainerList gamesA;           /* +0x4c the game lists (swapped as one is filled) */
    ContainerList gamesB;           /* +0x60 */
    u8          pad74[4];
} QuadzillaUINetworkManager;

/* a queue guarded by a lock (0x10 B; the chat's lines waiting) */
typedef struct LockedQueue {
    ContainerQueue queue;           /* +0x0 */
    struct Lock *lock;              /* +0xc a PSXEOLock */
} LockedQueue;

/* a login's session, given back with each request (0x9c B) */
/* a server's address (0x18 B; Medius's NetAddress) */
typedef struct NetAddress {
    s32         type;               /* +0x00 */
    char        address[0x10];      /* +0x04 */
    u32         port;               /* +0x14 */
} NetAddress;

/* a connection's description (0x9c B; Medius's NetConnectionInfo). The
   compiler copies it member by member: the two scalars as words, the
   addresses four words at a time through float registers, the server key
   in a word loop, the two keys byte by byte; the last two bytes are
   padding and are not copied */
typedef struct NetSession {
    s32         type;               /* +0x00 */
    NetAddress  addresses[2];       /* +0x04 */
    s32         worldId;            /* +0x34 */
    u32         serverKey[0x10];    /* +0x38 */
    char        sessionKey[0x11];   /* +0x78 Medius's SessionKey (each request's) */
    char        accessKey[0x11];    /* +0x89 its AccessKey */
} NetSession;

/* QuadzillaNetworkConnection (vtable 0x45fe50 : GameObject, 0x190 B): a
   lobby server's connection - its address, the login's steps (each a u8
   state machine), the session's heartbeat, two game lists */
typedef struct QuadzillaNetworkConnection {
    GameObject  base;               /* +0x000 */
    u8          flags;              /* +0x030 NCF_* */
    u8          pad31[7];
    char        server[0x10];       /* +0x038 the server's address (ReadConfig) */
    s32         port;               /* +0x048 10075 */
    s32         netState;           /* +0x04c the library's connection: 1 up, 2 going, 3 failed */
    NetSession  session;            /* +0x050 */
    s32         world;              /* +0x0ec the world (game) joined (-1) */
    char        user[0x10];         /* +0x0f0 */
    s32         userId;             /* +0x100 (-1) */
    s32         failed;             /* +0x104 the server lost (no heartbeat answer) */
    NetTimer    keepAlive;          /* +0x108 15 s without the server's answer: failed */
    u8          loginAction;        /* +0x120 (5) */
    u8          action;             /* +0x121 NCA_*: what Update does */
    u8          loginStep;          /* +0x122 Login's state (NCL_*) */
    u8          connectState;       /* +0x123 */
    u8          accountState;       /* +0x124 */
    u8          field_125;          /* +0x125 */
    u8          nameState;          /* +0x126 */
    u8          loginState;         /* +0x127 */
    u8          field_128;          /* +0x128 */
    u8          field_129;          /* +0x129 */
    u8          field_12a;          /* +0x12a */
    u8          field_12b;          /* +0x12b */
    u8          field_12c;          /* +0x12c */
    u8          listState;          /* +0x12d the game list's request */
    u8          listRefresh;        /* +0x12e 0: refresh the list; 5 done */
    u8          joinStep;           /* +0x12f MGCL: the session id's request */
    u8          joinSub;            /* +0x130 */
    u8          status;             /* +0x131 NCS_*: 1 logged in, 3 failed, 4 idle */
    u8          endState;           /* +0x132 MGCL: the game's end */
    u8          listResult;         /* +0x133 (4) */
    u8          field_134;          /* +0x134 (4) */
    u8          field_135;          /* +0x135 (4) */
    u8          pad136[2];
    s32         badLogin;           /* +0x138 the account refused */
    s32         handle;             /* +0x13c the library's connection (-1) */
    ContainerList *games;           /* +0x140 the list shown (count first) */
    ContainerList *gamesNext;       /* +0x144 the list being filled */
    NetTimer    heartbeat;          /* +0x148 10 s between the session's updates */
    NetTimer    stepTimer;          /* +0x160 a request's 30 s */
    ContainerList peers;            /* +0x178 */
    u8          pad18c[4];
} QuadzillaNetworkConnection;

#define NCF_HOSTING             0x01
#define NCF_02                  0x02
#define NCF_UP                  0x04    /* the library initialized */

#define NCA_NONE                0
#define NCA_LOGIN               1
#define NCA_LOGGING_IN          2
#define NCA_CREATE              3       /* an account made, then logged in */
#define NCA_CREATING            4

#define NCS_BUSY                0
#define NCS_DONE                1
#define NCS_FAILED              3
#define NCS_IDLE                4

/* QuadzillaNetworkConnection's own slots (byte offsets from the vptr) */
#define NC_SLOT_RESET           0x74    /* 27 (ContainerList *games, ContainerList *next) */
#define NC_SLOT_LOGIN           0x78    /* 28 */
#define NC_SLOT_CREATE          0x7c    /* 29 */
#define NC_SLOT_30              0x80    /* 30 */
#define NC_SLOT_REFRESH         0x84    /* 31 the lists cleared */
#define NC_SLOT_START_SESSION   0x88    /* 32 the library's session (1 done) */
#define NC_SLOT_CLEAR_LIST      0x8c    /* 33 (ContainerList *) */
#define NC_SLOT_UPDATE          0x90    /* 34 pure: Login's steps */
#define NC_SLOT_HEARTBEAT       0x94    /* 35 pure (int force) */
#define NC_SLOT_READ_CONFIG     0x98    /* 36 (const char *name) */

/* the Medius chat (0x74 B): the line typed, the channel, the lines
   waiting to be shown */
typedef struct MediusChat {
    char        text[0x44];         /* +0x00 the line typed (0x3f chars) */
    s32         length;             /* +0x44 */
    s32         channel;            /* +0x48 CHAT_* */
    char        name[0xc];          /* +0x4c the player's ("Default") */
    s32         game;               /* +0x58 CHAT_GAME's */
    LockedQueue lines;              /* +0x5c the messages waiting */
    float       wait;               /* +0x6c before the next one is shown (2 s) */
    struct LobbyChat *view;         /* +0x70 */
} MediusChat;

#define CHAT_RACE               1
#define CHAT_FREESTYLE          2
#define CHAT_GAME               3

/* a Medius request's header: the session key and the account name */
typedef struct MediusRequestHead {
    char        key[0x15];          /* +0x00 "1" */
    char        name[0x11];         /* +0x15 */
    u8          pad26[2];
} MediusRequestHead;

/* MediusNetworkConnection (vtable 0x45fdb0 : QuadzillaNetworkConnection,
   0x480 B; g_mediusConnection) */
typedef struct MediusNetworkConnection {
    QuadzillaNetworkConnection base; /* +0x000 */
    char        statName[0x11];     /* +0x190 the heartbeat's request: the account */
    u8          pad1a1[3];
    s32         statWorld;          /* +0x1a4 */
    char        statText[0x100];    /* +0x1a8 "" */
    char        stateName[0x11];    /* +0x2a8 the user state's request */
    u8          pad2b9[3];
    s32         userState;          /* +0x2bc 0 online, 1 in a game, 2 left */
    s32         lastStatus;         /* +0x2c0 */
    s32         loginStatus;        /* +0x2c4 */
    s32         field_2c8;          /* +0x2c8 */
    s32         lobby;              /* +0x2cc the MGCL's lobby (-1) */
    char        accountName[0x20];  /* +0x2d0 a new account's */
    char        accountPass[0x20];  /* +0x2f0 */
    s32         inSession;          /* +0x310 */
    u8          pad314[0x154];
    s32         kind;               /* +0x468 the channel's: 1 race, 2 freestyle, 3 games (-1) */
    s32         count;              /* +0x46c the games on the page */
    s32         page;               /* +0x470 the list's page (from 1) */
    s32         sorting;            /* +0x474 the list asked whole (sorted) */
    MediusChat *chat;               /* +0x478 */
    u8          pad47c[4];
} MediusNetworkConnection;

/* MGCLNetworkConnection (vtable 0x45fd10 : QuadzillaNetworkConnection,
   0x350 B; g_mgclConnection): the hosted game's session */
typedef struct MGCLNetworkConnection {
    QuadzillaNetworkConnection base; /* +0x000 */
    u8          pad190[0x11];
    u8          joinResult;         /* +0x1a1 (4) */
    u8          field_1a2;          /* +0x1a2 (4) */
    u8          joinState;          /* +0x1a3 the game's creation */
    u8          gameInfo[0x12];     /* +0x1a4 the session's (MgclLib_003b1688) */
    u16         field_1b6;          /* +0x1b6 1 */
    u16         field_1b8;          /* +0x1b8 0x100 */
    u16         field_1ba;          /* +0x1ba */
    u16         players16;          /* +0x1bc */
    u8          pad1be[2];
    s32         field_1c0;          /* +0x1c0 */
    char        hostName[0x11];     /* +0x1c4 the world's update (MediusLib_003ae628) */
    u8          pad1d5[3];
    s32         gameId;             /* +0x1d8 (-1) */
    s32         players;            /* +0x1dc */
    char        gameName[0x40];     /* +0x1e0 "<name>_<world>" */
    char        gameText[0x100];    /* +0x220 */
    s32         field_320;          /* +0x320 1 */
    s32         maxPlayers;         /* +0x324 4 (2 two-player) */
    s32         field_328;          /* +0x328 1 */
    s32         field_32c;          /* +0x32c 1 */
    s32         channel;            /* +0x330 the Medius channel's kind */
    s32         lobby;              /* +0x334 */
    s32         full;               /* +0x338 no room left */
    s32         field_33c;          /* +0x33c */
    s32         open;               /* +0x340 1, 2 taking players, 3 */
    s32         lobbyId;            /* +0x344 (-1) */
    s32         sessionId;          /* +0x348 (-1) */
    u8          pad34c[4];
} MGCLNetworkConnection;

/* a LAN host's address (0x14 B) */
typedef struct LanAddr {
    char        addr[0x10];         /* +0x00 */
    s32         port;               /* +0x10 */
} LanAddr;

/* LanNetworkConnection (vtable 0x45fc90 : GameObject, 0x80 B;
   g_lanConnection) */
typedef struct LanNetworkConnection {
    GameObject  base;               /* +0x00 */
    ContainerList listeners;        /* +0x30 (vptr'd: slot 0 OnGameFound(LanAddr),
                                       slot 1 OnGameInfo(info)) */
    ContainerList queries;          /* +0x44 the hosts asked for their info (0x10 B each) */
    NetTimer    timer;              /* +0x58 */
    s32         handle;             /* +0x70 the session's (-1) */
    s32         kind;               /* +0x74 1 race, else freestyle */
    s32         dropped;            /* +0x78 the game lost */
    u8          pad7c[4];
} LanNetworkConnection;

extern GameObject *g_networkUI;                 /* 0x004b7e60 the QuadzillaUINetworkManager */
extern GameObject *g_mediusConnection;          /* 0x004b7e68 */
extern GameObject *g_mgclConnection;            /* 0x004b7e70 */
extern GameObject *g_lanConnection;             /* 0x004b7e78 */
extern u8    g_netMessage[0x2c];                /* 0x004b7e30 the UI's network message */
extern s32   g_lanSocket;                       /* 0x00408b60 the LAN query's message id */
extern s32   g_lanInfoMsg;                      /* 0x00408b68 the LAN info's */
extern s32   g_netSession;                      /* 0x00408b70 the UI message's */

QuadzillaUINetworkManager *QuadzillaUINetworkManager_ctor(QuadzillaUINetworkManager *self,
                                                          int active);          /* 0x003140a0 */
QuadzillaUINetworkManager *QuadzillaUINetworkManager_dtor(QuadzillaUINetworkManager *self,
                                                          short flag);          /* 0x00314120 */
QuadzillaUINetworkManager *QuadzillaUINetworkManager_Initialize(QuadzillaUINetworkManager *self); /* 0x00314260 */
int   QuadzillaUINetworkManager_Start(GameObject *self, s32 mode);              /* 0x003142b0 */
int   QuadzillaUINetworkManager_Connect(GameObject *self);                      /* 0x003142e0 */
int   QuadzillaUINetworkManager_Open(GameObject *self, s32 config);             /* 0x00314410 */
void  QuadzillaUINetworkManager_Reset(GameObject *self);                        /* 0x003144a0 */
int   QuadzillaUINetworkManager_RegisterMessages(GameObject *self);             /* 0x003144f0 */
int   QuadzillaUINetworkManager_Opened(GameObject *self, s32 host);             /* 0x00314670 */
int   QuadzillaUINetworkManager_Tick(QuadzillaUINetworkManager *self, float dt); /* 0x003146d0 */
QuadzillaNetworkConnection *QuadzillaNetworkConnection_ctor(QuadzillaNetworkConnection *self); /* 0x00314880 */
QuadzillaNetworkConnection *QuadzillaNetworkConnection_dtor(QuadzillaNetworkConnection *self,
                                                            short flag);        /* 0x00314940 */
int   QuadzillaNetworkConnection_Reset(QuadzillaNetworkConnection *self, ContainerList *games,
                                       ContainerList *next);                    /* 0x003149c0 */
int   QuadzillaNetworkConnection_Login(QuadzillaNetworkConnection *self);       /* 0x00314a80 */
int   QuadzillaNetworkConnection_Create(QuadzillaNetworkConnection *self);      /* 0x00314aa0 */
int   QuadzillaNetworkConnection_Slot30(QuadzillaNetworkConnection *self);      /* 0x00314ab0 */
void  QuadzillaNetworkConnection_Refresh(QuadzillaNetworkConnection *self);     /* 0x00314ac0 */
void  QuadzillaNetworkConnection_ClearList(QuadzillaNetworkConnection *self, ContainerList *list); /* 0x00314b20 */
int   QuadzillaNetworkConnection_StartSession(QuadzillaNetworkConnection *self); /* 0x00314ba0 */
int   QuadzillaNetworkConnection_Tick(QuadzillaNetworkConnection *self, float dt); /* 0x00314cd0 */
int   QuadzillaNetworkConnection_ReadConfig(QuadzillaNetworkConnection *self, const char *name); /* 0x00314d30 */
s32   Keyboard_CharOf(s32 code, s32 modifiers);                                 /* 0x00314da0 */
void  NetName_Pack(const char *name, char *out);                                /* 0x00314df0 */
void  NetName_Unpack(const char *in, char *out);                                /* 0x00314e50 */
void  NetInt_Pack(s32 value, u8 *out);                                          /* 0x00314ea0 */
void  NetInt_Unpack(const char *in, s32 *out);                                  /* 0x00314ef0 */
void  ChatHeader_Pack(s32 channel, s32 game, const char *name, char *out);      /* 0x00314f40 */
void  ChatHeader_Unpack(const char *in, s32 *channel, s32 *game, char *name);   /* 0x00315010 */
LockedQueue *LockedQueue_ctor(LockedQueue *self);                               /* 0x00315080 */
LockedQueue *LockedQueue_dtor(LockedQueue *self, short flag);                   /* 0x003150d0 */
void  LockedQueue_Push(LockedQueue *self, void *item);                          /* 0x00315140 */
void *LockedQueue_Pop(LockedQueue *self);                                       /* 0x003151a0 */
void  LockedQueue_Clear(LockedQueue *self);                                     /* 0x00315220 */
MediusChat *MediusChat_ctor(MediusChat *self, const char *name, s32 channel);   /* 0x00315270 */
MediusChat *MediusChat_dtor(MediusChat *self, short flag);                      /* 0x00315350 */
void  ChatInput_Clear(void *self);                                              /* 0x003153c0 */
void  ChatInput_AddChar(void *self, s32 c);                                     /* 0x003153e0 */
void  ChatInput_DelChar(void *self);                                            /* 0x00315410 */
void  ChatInput_Send(void *self);                                               /* 0x00315440 */
char *ChatInput_Text(void *self);                                               /* 0x003154b0 */
void  MediusChat_Receive(void *list, const u8 *r, const u8 *data);             /* 0x003154c0 */
void  MediusChat_JoinRaceChannel(void *self);                                   /* 0x00315560 */
void  MediusChat_JoinFreestyleChannel(void *self);                              /* 0x003155a0 */
void  MediusChat_JoinGameChannel(void *self, s32 game);                         /* 0x003155e0 */
void  MediusChat_Queue(void *list, void *item);                              /* 0x00315640 */
void  ChatInput_Close(void *self);                                              /* 0x00315650 */
void  MediusChat_ChannelDone(void);                                             /* 0x00315660 */
void  ChatInput_Leave(void *self);                                              /* 0x00315670 */
void  ChatInput_Join(void *self);                                               /* 0x003156c0 */
void  MediusChat_Tick(MediusChat *self, float dt);                              /* 0x00315710 */
void  MediusChat_ShowNext(MediusChat *self);                                    /* 0x00315750 */
int   MediusGame_Compare(const void *a, const void *b);                         /* 0x003157c0 */
GameObject *MediusNetworkConnection_ctor(GameObject *self);                     /* 0x003158b0 */
MediusNetworkConnection *MediusNetworkConnection_dtor(MediusNetworkConnection *self,
                                                      short flag);              /* 0x00315930 */
int   MediusNetworkConnection_Reset(MediusNetworkConnection *self, ContainerList *games,
                                    ContainerList *next, s32 quiet);           /* 0x003159b0 */
void  MediusNetworkConnection_Disconnect(GameObject *self);                     /* 0x00315b20 */
void  MediusNetworkConnection_SetLists(MediusNetworkConnection *self, ContainerList *games,
                                       ContainerList *next);                    /* 0x00315bd0 */
int   MediusNetworkConnection_Tick(MediusNetworkConnection *self, float dt);    /* 0x00315be0 */
s32   MediusNetworkConnection_LoginStep(MediusNetworkConnection *self, s32 a1, s32 noAccount,
                                        s32 create);                            /* 0x00315ce0 */
s32   MediusNetworkConnection_ConnectStep(MediusNetworkConnection *self);       /* 0x00315f60 */
void  MediusNetworkConnection_Connect(MediusNetworkConnection *self);           /* 0x003160b0 */
s32   MediusNetworkConnection_NameStep(MediusNetworkConnection *self);          /* 0x00316170 */
void  MediusNetworkConnection_Reconnect(MediusNetworkConnection *self);         /* 0x00316250 */
s32   MediusNetworkConnection_AccountStep(MediusNetworkConnection *self, s32 create); /* 0x003163c0 */
s32   MediusNetworkConnection_ListStep(MediusNetworkConnection *self);          /* 0x00316550 */
void  MediusNetworkConnection_SwapLists(MediusNetworkConnection *self);         /* 0x003167e0 */
void  MediusNetworkConnection_NextPage(GameObject *self);                       /* 0x00316830 */
void  MediusNetworkConnection_PrevPage(GameObject *self);                       /* 0x00316880 */
void  MediusNetworkConnection_BackPage(GameObject *self);                              /* 0x003168c0 */
int   MediusConnection_JoinGame(struct MediusNetworkConnection *self, s32 game);                    /* 0x003168f0 */
s32   MediusNetworkConnection_JoinStep(MediusNetworkConnection *self, s32 game); /* 0x00316be0 */
int   MediusConnection_LeaveGame(GameObject *self);                             /* 0x00316ce0 */
void  MediusNetworkConnection_SendChat(MediusNetworkConnection *self, const char *head,
                                       const char *text);                       /* 0x00316df0 */
void  MediusConnection_Reset(GameObject *self);                                 /* 0x00316e70 */
void  MediusNetworkConnection_Heartbeat(MediusNetworkConnection *self, s32 force); /* 0x00316ed0 */
void  MediusNetworkConnection_UpdateList(MediusNetworkConnection *self);        /* 0x00316fe0 */
void  MediusNetworkConnection_Update(MediusNetworkConnection *self);            /* 0x003170a0 */
int   MediusConnection_003171f0(GameObject *self, s32 kind, void (*done)(void)); /* 0x003171f0 */
int   MediusConnection_00317290(GameObject *self, s32 kind, void (*done)(void)); /* 0x00317290 */
int   MediusConnection_00317330(MediusNetworkConnection *self, void (*done)(void));          /* 0x00317330 */
GameObject *MGCLNetworkConnection_ctor(GameObject *self);                       /* 0x003173d0 */
MGCLNetworkConnection *MGCLNetworkConnection_dtor(MGCLNetworkConnection *self, short flag); /* 0x00317410 */
int   MGCLNetworkConnection_Reset(MGCLNetworkConnection *self, ContainerList *games,
                                  ContainerList *next, s32 quiet);             /* 0x00317480 */
void  MGCLNetworkConnection_Disconnect(GameObject *self);                       /* 0x00317610 */
void  MGCLNetworkConnection_SetLists(MGCLNetworkConnection *self, ContainerList *games,
                                     ContainerList *next);                      /* 0x00317670 */
int   MGCLConnection_CreateGame(GameObject *self, const char *name);            /* 0x00317680 */
int   MGCLNetworkConnection_Tick(MGCLNetworkConnection *self, float dt);        /* 0x003176d0 */
s32   MGCLNetworkConnection_LoginStep(MGCLNetworkConnection *self, s32 a1);     /* 0x003177c0 */
s32   MGCLNetworkConnection_ConnectStep(MGCLNetworkConnection *self);           /* 0x00317990 */
void  MGCLNetworkConnection_Connect(MGCLNetworkConnection *self);               /* 0x00317aa0 */
s32   MGCLNetworkConnection_NameStep(MGCLNetworkConnection *self);              /* 0x00317b10 */
void  MGCLNetworkConnection_Reconnect(MGCLNetworkConnection *self);             /* 0x00317c10 */
s32   MGCLNetworkConnection_LoginStateStep(MGCLNetworkConnection *self);        /* 0x00317d60 */
int   MGCLNetworkConnection_MakeGame(MGCLNetworkConnection *self, const char *name); /* 0x00317e30 */
s32   MGCLNetworkConnection_MakeStep(MGCLNetworkConnection *self);              /* 0x00318070 */
int   MGCLConnection_CloseGame(GameObject *self);                               /* 0x00318150 */
int   MGCLNetworkConnection_Host(MGCLNetworkConnection *self, const char *name); /* 0x00318200 */
void  MGCLNetworkConnection_EndGame(GameObject *self);                          /* 0x003183b0 */
s32   MGCLNetworkConnection_EndStep(MGCLNetworkConnection *self);               /* 0x00318420 */
s32   MGCLNetworkConnection_JoinStep(MGCLNetworkConnection *self);              /* 0x003184c0 */
s32   MGCLNetworkConnection_SessionStep(MGCLNetworkConnection *self);           /* 0x003185a0 */
void  MGCLNetworkConnection_Heartbeat(MGCLNetworkConnection *self, s32 force);  /* 0x00318640 */
void  MGCLNetworkConnection_Update(MGCLNetworkConnection *self);                /* 0x003187b0 */
struct LanGame *LanGame_FromAddress(struct LanGame *out, const s32 *addr);      /* 0x00318870 */
int   LanGame_SameHost(const struct LanGame *a, const struct LanGame *b);       /* 0x003188e0 */
GameObject *LanNetworkConnection_ctor(GameObject *self);                        /* 0x00318930 */
LanNetworkConnection *LanNetworkConnection_dtor(LanNetworkConnection *self, short flag); /* 0x003189d0 */
int   LanConnection_Open(LanNetworkConnection *self, const void *join);         /* 0x00318a60 */
int   LanNetworkConnection_StartSession(LanNetworkConnection *self);            /* 0x00318db0 */
int   LanNetworkConnection_EndGame(GameObject *self);                           /* 0x00318e50 */
int   LanNetworkConnection_Tick(LanNetworkConnection *self, float dt);          /* 0x00318ef0 */
int   LanConnection_AddListener(GameObject *self, void *listener);              /* 0x00318f30 */
int   LanConnection_RemoveListener(GameObject *self, void *listener);           /* 0x00318f40 */
void  LanNetworkConnection_GameFound(LanNetworkConnection *self, const LanAddr *addr); /* 0x00318f50 */
void  LanNetworkConnection_GameInfo(LanNetworkConnection *self, const void *info); /* 0x00318fe0 */
void  LanNetworkConnection_OnSearchReply(const char *addr, s32 port);           /* 0x00319050 */
void  LanConnection_Search(GameObject *self);                                   /* 0x003190a0 */
void  LanConnection_Poll(GameObject *self);                                     /* 0x003190b0 */
void  LanNetworkConnection_AddQuery(LanNetworkConnection *self, const u8 *addr); /* 0x003191d0 */
void  LanConnection_Start(GameObject *self);                                    /* 0x00319220 */
s32   LanNetworkConnection_OnQuery(s32 a0, s32 a1, s32 a2, const void *data);   /* 0x00319230 */
s32   LanNetworkConnection_OnInfo(s32 a0, s32 a1, s32 a2, const void *data);    /* 0x00319260 */

#endif /* CURATED_NETWORK_CONNECTIONS_H */
