/* Types of the "dme" library (version 1.23.0003): peer connections, shared network objects, streams, messages.
   Names are ours, from what the code does. */
#ifndef DME_H
#define DME_H
#include "types.h"
#include "libc.h"
#include "rt.h"

typedef enum DmeError {
    DME_OK = 0,
    DME_ERR_NOT_READY = 8,
    DME_ERR_SEND = 13,
    DME_ERR_NO_MEMORY = 22,
    DME_ERR_BAD_ARG = 23,
    DME_ERR_TOO_LONG = 31
} DmeError;

#define MAX_CONNECTIONS 4
#define MAX_CLIENTS 256
#define MAX_OBJECTS 4096
#define MAX_MSG_CLASSES 6
#define MAX_MSG_TYPES 256
#define MAX_PAYLOAD 510
#define CLIENT_SERVER 0xffff
#define CLIENT_ALL -1
#define NO_CLIENT 256
#define PATH_NONE 2                                         /* paths 0 and 1 are the client's two addresses */

/* an enum and not an int: the compiler then moves loads of ints over stores to it, as the original does */
typedef enum NetState { NET_NONE, NET_1, NET_2, NET_MASTER, NET_CLIENT } NetState;
/* the end of a connect, as the game is told it (the codes of the RT layer have the same numbers) */
typedef enum ConnectEvent { EVENT_OK, EVENT_1, EVENT_2, EVENT_3, EVENT_4, EVENT_5, EVENT_6, EVENT_7, EVENT_8, EVENT_9 } ConnectEvent;

typedef struct Address {                                    /* 24 bytes */
    int kind;                                               /* 1 = outside, 2 = local */
    char ip[16];
    int port;
} Address;

typedef struct AddressPair { Address a[2]; } AddressPair;

typedef struct ObjectRange {                                /* the objects and streams that a client owns */
    int time;                                               /* 0x00: when it came, 0 = not yet */
    u16 next;                                               /* 0x04: the object to create next, 4096 = none */
    u16 first;                                              /* 0x06 */
    u16 count;                                              /* 0x08 */
    u16 firstStream;                                        /* 0x0a */
    u16 numStreams;                                         /* 0x0c */
    char name[12];                                          /* 0x0e */
} ObjectRange;

typedef struct Client {                                     /* 104 bytes */
    AddressPair address;
    NetState state;                                         /* 0x30 */
    int numObjects;                                         /* 0x34 */
    int numStreams;                                         /* 0x38 */
    u16 f3c;
    int joinOrder;                                          /* 0x40: the client with the lowest one becomes the master */
    NetTime timer;                                             /* 0x44 */
    int f4c;
    char pad50[8];
    u8 path;                                                /* 0x58: which address answers: 0, 1; 2 = none yet, 3 = unknown */
    u8 active;                                              /* 0x59 */
    char pad5a[2];
    NetTime lastTime;                                          /* 0x5c */
    char isNew;                                             /* 0x64 */
    char f65;
    u8 status;                                              /* 0x66: 1 = relayed by others */
    char f67;
} Client;

typedef void (*ConnectCallback)(int conn, NetState state, ConnectEvent event, int error);
typedef void (*JoinCallback)(int conn, int index, char *ip);
typedef void (*LeaveCallback)(int conn, int index, char *ip);

typedef struct Connection {
    Client *clients[MAX_CLIENTS];
    int myIndex;                                            /* 0x400 */
    int master;                                             /* 0x404 */
    char ip[16];                                            /* 0x408 */
    char name[16];                                          /* 0x418 */
    JoinCallback onJoin;                                    /* 0x428 */
    LeaveCallback onLeave;                                  /* 0x42c */
    NetState state;                                         /* 0x430: 1 = connected, 2 = connecting, 3 = not connected */
    int context;                                            /* 0x434 */
    int numClients;                                         /* 0x438 */
    int maxClients;                                         /* 0x43c */
} Connection;

typedef struct Object {                                     /* 1332 bytes */
    u8 type;                                                /* 0x00 */
    u8 filter;                                              /* 0x01: which clients get it, 0 = all */
    u8 flag2;
    u8 flag3;
    int holder;                                             /* 0x04: who may change it, -1 = nobody */
    int owner;                                              /* 0x08 */
    char name[16];                                          /* 0x0c */
    void *data;                                             /* 0x1c */
    void *fields;                                           /* 0x20: the values which the others have */
    u32 expires;                                            /* 0x24 */
    u32 interval;                                           /* 0x28 */
    u32 sentTime;                                           /* 0x2c */
    u32 times[MAX_CLIENTS];                                 /* 0x30 */
    u32 fieldTimes[64];                                     /* 0x430 */
    int f530;
} Object;

typedef struct Field {                                      /* a field of an object type */
    int f0;
    int size;                                               /* 0x04 */
    int count;                                              /* 0x08 */
    u32 type;                                               /* 0x0c */
    u32 interval;                                           /* 0x10 */
    int mode;                                               /* 0x14: 0 = not sent alone, 1 = when it changes, else over the limit */
    double limit;                                           /* 0x18 */
    u8 flags;                                               /* 0x20 */
} Field;

typedef struct ObjectType {                                 /* 552 bytes */
    int size;
    int numFields;                                          /* 0x04 */
    char name[32];                                          /* 0x08 */
    Field *fields[64];                                      /* 0x28 */
    int offsets[64];                                        /* 0x128 */
} ObjectType;

typedef struct ClientSet {
    char bits[MAX_CLIENTS / 8 + 1];
    int first;                                              /* 0x24 */
    int last;                                               /* 0x28 */
} ClientSet;

typedef struct PoolItem {                                   /* 68 bytes: a stream of data to other clients */
    u8 used;                                                /* 2 = open */
    u8 filter;                                              /* 0x01 */
    u8 flag2;
    u8 kind;                                                /* 0x03 */
    u8 closing;                                             /* 0x04 */
    u8 toAll;                                               /* 0x05 */
    int target;                                             /* 0x08 */
    int from;                                               /* 0x0c */
    char *data;                                             /* 0x10 */
    char *end;                                              /* 0x14 */
    char *position;                                         /* 0x18 */
    int f1c;
    int rate;                                               /* 0x20 */
    u16 f24;
    u16 minSize;                                            /* 0x26 */
    u32 sentTime;                                           /* 0x28 */
    Ring buffer;                                            /* 0x2c */
} PoolItem;

typedef struct Reassembly {                                 /* 44 bytes: a message which arrives in fragments */
    int state;
    u32 count;
    int total;
    int received;                                           /* 0x0c */
    int from[4];                                            /* 0x10 */
    u32 time;                                               /* 0x20 */
    u8 *map;                                                /* 0x24: which fragments are here */
    char *data;                                             /* 0x28 */
} Reassembly;

typedef struct MsgInfo {                                    /* a message type: its fields in the order of the network */
    int fieldCount;
    struct { int offset; short size, count; } field[32];
    int (*handler)(int context, int conn, int from, void *data); /* 0x104 */
} MsgInfo;

/* parameters and results of the public calls */
typedef struct InitParams { int version, appId; void *keys; int port; } InitParams;
typedef struct Result { int version, error, conn; } Result; /* first fields of every result */

typedef struct InitResult {
    int version;
    DmeError error;                                         /* the enum and not int: its stores do not order those to ints (Init) */
    char text[16];
} InitResult;

typedef struct NatServer {                                  /* 24 bytes */
    int kind;                                               /* 1 = none, 3 = by address */
    char ip[16];
    u16 port;
} NatServer;

typedef struct ConnectInfo {                                /* 156 bytes */
    int kind;                                               /* 1 = through a server, 2 = peer to peer, 3 */
    int f4;
    char ip[16];
    u16 port;                                               /* 0x18 */
    NatServer nat;                                          /* 0x1c */
    int context;                                            /* 0x34 */
    int key[16];                                            /* 0x38 */
    char user[17];                                          /* 0x78 */
    char password[17];                                      /* 0x89 */
} ConnectInfo;

typedef struct ConnectParams {                              /* 180 bytes */
    int version;
    int maxClients;
    ConnectInfo info;
    ConnectCallback onConnect;                              /* 0xa4 */
    ConnectCallback onEvent;                                /* 0xa8 */
    JoinCallback onJoin;                                    /* 0xac */
    LeaveCallback onLeave;                                  /* 0xb0 */
} ConnectParams;

typedef struct HostParams {                                 /* 20 bytes */
    int version;
    ConnectCallback onConnect;
    JoinCallback onJoin;
    LeaveCallback onLeave;
    int maxClients;
} HostParams;

typedef struct PeerParams { int version; AddressPair address; } PeerParams; /* 52 bytes */
typedef struct PeerInfo { int kind; AddressPair address; } PeerInfo; /* what 0x0039a5d0 takes: kind 2 */
typedef struct NatParams { int version; void *callback; NatServer server; } NatParams; /* 32 bytes */
typedef struct NatAnswer { int ok, error; AddressPair address; } NatAnswer;

typedef struct Try {                                        /* 36 bytes: an address which we try to reach directly */
    u8 state;                                               /* 1 = new, 2 = sent, 3 = answered, 4 = failed */
    char ip[16];
    u16 port;                                               /* 0x12 */
    NetTime timer;                                             /* 0x14 */
    u32 elapsed;                                            /* 0x1c */
    void (*callback)(int error, char *ip, int time);        /* 0x20 */
} Try;

typedef struct PingEntry {                                  /* 28 bytes: a ping whose answer we wait for */
    u8 ip[4];
    u16 port;
    int kind;                                               /* 0x08 */
    void (*callback)(int error, char *ip, int time, int data, int conn, int index);
    int time;                                               /* 0x10 */
    int conn;                                               /* 0x14 */
    int index;                                              /* 0x18 */
} PingEntry;

typedef struct LinkStatus {                                 /* 24 bytes */
    int size;
    int errors[MAX_CONNECTIONS];
    int direct;                                             /* 0x14 */
} LinkStatus;

typedef struct TimeBlock {                                  /* times of a client's answers */
    u32 times[100];
    u32 count;                                              /* 0x190 */
    int next;                                               /* 0x194 */
    NetTime timer;                                             /* 0x198 */
} TimeBlock;

typedef struct Rates { float v[8]; } Rates;

typedef void (*NatCallback)(NatAnswer *);
typedef void (*JoinedCallback)(int conn, int index);
typedef void (*MasterCallback)(int conn, int index);
typedef void (*ObjectCallback)(u32 client, u32 object);
typedef void (*FieldCallback)(u32 client, u32 object, u32 field);
typedef void (*ReadyCallback)(int error);
typedef int (*ObjectFilter)(int client, int index);
typedef void (*GatewayCallback)(char *ip, int port);
typedef void (*StreamCallback)(int client, int index, void *data, int length);
typedef void (*StreamClosedCallback)(int client, int index);

/* messages, as they are in memory */
typedef struct FragmentHeader {                             /* 20 bytes */
    u8 msgClass;
    u8 msgType;
    u16 size;
    u16 count;
    u16 index;
    u8 sequence;
    int total;
    int offset;
} FragmentHeader;

typedef struct RangeMessage {                               /* 36 bytes: the objects and streams of a client */
    u8 index;
    u8 f1;
    int time;                                               /* 0x04 */
    u16 next;                                               /* 0x08 */
    u16 first;                                              /* 0x0a */
    u16 count;                                              /* 0x0c */
    u16 firstStream;                                        /* 0x0e */
    u16 numStreams;                                         /* 0x10 */
    char pad12[4];
    char name[12];                                          /* 0x16 */
} RangeMessage;

typedef struct KeyMessage { char conn; u8 index; u8 ip[4]; int key[16]; } KeyMessage; /* 72 bytes, key at 0x08 */
typedef struct ServerKeyMessage { u8 ip[4]; int key[16]; } ServerKeyMessage; /* 68 bytes */
typedef struct LeaveMessage { char conn; u8 index; } LeaveMessage;
typedef struct GatewayMessage { int appId; } GatewayMessage;
typedef struct GatewayAnswer { int port; u8 ip[4]; } GatewayAnswer;
typedef struct AskJoinMessage { u8 index; u16 numObjects, numStreams; } AskJoinMessage;
typedef struct WelcomeMessage { int time; u16 first, firstStream; } WelcomeMessage;
typedef struct PingMessage { int time; u8 slot; char request; } PingMessage;
typedef struct TimeMessage { int time; } TimeMessage;
typedef struct StatusMessage { char status; } StatusMessage;
typedef struct RefusedMessage { int reason; } RefusedMessage;
typedef struct JoinOrderMessage { int joinOrder; } JoinOrderMessage;
typedef struct JoinMessage { u8 kind, index, numObjects, numStreams; } JoinMessage;

typedef struct StateMessage {                               /* 12 bytes */
    u8 state;
    u8 index;
    u8 numObjects;
    u8 numStreams;
    u16 f4;
    int joinOrder;                                          /* 0x08 */
} StateMessage;

typedef struct AddressMessage { int local, outside; u16 localPort, outsidePort; } AddressMessage; /* 12 bytes */

typedef struct ClientMessage {                              /* 16 bytes: where a client is */
    int local;
    int outside;
    u16 localPort;
    u16 outsidePort;
    u8 conn;                                                /* 0x0c */
    u8 index;
    u8 master;
    u8 maxClients;
} ClientMessage;

typedef struct ClientLeftMessage {                          /* 16 bytes */
    u8 conn;
    u8 index;
    char pad2[2];
    u8 local[4];                                            /* 0x04 */
    u8 outside[4];                                          /* 0x08 */
    u16 localPort;                                          /* 0x0c */
    u16 outsidePort;                                        /* 0x0e */
} ClientLeftMessage;

typedef struct CreateMessage {                              /* 26 bytes, then the fields */
    u8 owner;
    u8 type;
    u8 filter;
    u8 flag3;
    u8 flag2;
    short holder;                                           /* 0x06 */
    u16 index;                                              /* 0x08 */
    char name[16];                                          /* 0x0a */
} CreateMessage;

typedef struct UpdateMessage { u8 f0, count; u16 index; } UpdateMessage; /* 4 bytes, then the changed fields */
typedef struct ObjectMessage { u16 index; } ObjectMessage;
typedef struct OwnerMessage { u8 client; u16 index; } OwnerMessage;
typedef struct LeaveObjectsMessage { u8 index; } LeaveObjectsMessage;

typedef struct StreamMessage {                              /* 12 bytes, then the data */
    u8 index;
    u8 toAll;
    u8 kind;
    u8 filter;
    u8 flag2;
    u16 size;                                               /* 0x06 */
    u16 position;                                           /* 0x08 */
    u16 length;                                             /* 0x0a */
} StreamMessage;

typedef struct CloseStreamMessage { u8 index; } CloseStreamMessage;

/* variables */
extern u8 g_objectsReady; /* 0x0041d2e0 */
extern u32 g_objectConnection; /* 0x0041d2e8 */
extern u8 g_objectsJoined; /* 0x0041d2ec */
extern int g_dmeInitialized; /* 0x0041d2f0 */
extern u32 g_pingTime; /* 0x0041d2f4 */
extern int g_numObjects; /* 0x0041d2f8 */
extern ConnectCallback g_onConnect; /* 0x0041d2fc */
extern ConnectCallback g_onEvent; /* 0x0041d300 */
extern MasterCallback g_onNewMaster; /* 0x0041d304 */
extern u8 g_directActive; /* 0x0041d308 */
extern u32 g_lastTime; /* 0x0041d30c */
extern u8 g_messageError; /* 0x0041d310 */
extern u8 g_connecting; /* 0x0041d311 */
extern u8 g_joined; /* 0x0041d312 */
extern int g_sendBufferSize; /* 0x0041d314 */
extern int g_receiveBufferSize; /* 0x0041d318 */
extern char g_version[]; /* 0x0041d320 */
extern char g_versionId[]; /* 0x0041d330 */
extern u8 g_triesActive; /* 0x0041d347 */
extern PoolItem *g_pool; /* 0x0041d348 */
extern ObjectRange **g_ranges; /* 0x0050abe8 */
extern u8 g_udpBuffer[512]; /* 0x0050abf0 */
extern u8 g_tcpBuffer[512]; /* 0x0050adf0 */
extern u8 g_messageBuffer[]; /* 0x0050aff0 */
extern u8 g_createBuffer[]; /* 0x0050b5f0 */
extern u8 g_updateBuffer[]; /* 0x0050b7f0 */
extern u8 g_objectBuffer[]; /* 0x0050b9f0 */
extern u8 g_streamBuffer[]; /* 0x0050bbf0 */
extern Connection *g_connections[MAX_CONNECTIONS]; /* 0x0050bdf0 */
extern void *g_blocks[256]; /* 0x0050be00 */
extern NatServer g_natServer; /* 0x0050c200 */
extern NatAnswer g_natAnswer; /* 0x0050c218 */
extern NatCallback g_natCallback; /* 0x0050c250 */
extern NetTime g_keepAliveTimer; /* 0x0050c258 */
extern LinkStatus g_linkStatus; /* 0x0050c260 */
extern Try g_tries[256]; /* 0x0050c278 */
extern AddressPair g_localAddress; /* 0x00511a08 */
extern int g_master; /* 0x00511a38 */
extern u32 g_time; /* 0x00511a3c */
extern u16 g_dmePort; /* 0x00511a40 */
extern char g_senderIp[16]; /* 0x00511a48 */
extern MsgInfo *g_msgInfo[MAX_MSG_CLASSES][MAX_MSG_TYPES]; /* 0x00511a58 */
extern Object *g_objects[MAX_OBJECTS]; /* 0x00513258 */
extern ObjectCallback g_onCreate[16]; /* 0x00517258 */
extern FieldCallback g_onUpdate[16]; /* 0x00517298 */
extern ObjectCallback g_onDelete[16]; /* 0x005172d8 */
extern char g_objectState[MAX_OBJECTS]; /* 0x00517318 */
extern u8 g_numMsgTypes[MAX_MSG_CLASSES]; /* 0x00518318 */
extern u16 g_senderPort; /* 0x0051831e */
extern int g_serverPort; /* 0x00518320 */
extern int g_appId; /* 0x00518324 */
extern PingEntry g_pings[127]; /* 0x00518328 */
extern int g_elementCount; /* 0x0051910c */
extern int g_structCount; /* 0x00519110 */
extern int g_callbackCount; /* 0x00519114 */
extern int g_numStreamKinds; /* 0x00519118 */
extern u8 g_serverIp[4]; /* 0x00519120 */
extern GatewayCallback g_gatewayCallback; /* 0x00519124 */
extern JoinedCallback g_onRange; /* 0x00519128 */
extern JoinedCallback g_onRangeFree; /* 0x0051912c */
extern int g_joinState; /* 0x00519130 */
extern ReadyCallback g_onObjectsReady; /* 0x00519134 */
extern ObjectType g_objectTypes[16]; /* 0x00519138 */
extern ObjectFilter g_objectFilters[64]; /* 0x0051b3b8 */
extern void *g_streamKinds[16]; /* 0x0051b4b8 */
extern StreamCallback g_onStreamData[16]; /* 0x005254f8 */
extern StreamClosedCallback g_onStreamClosed[16]; /* 0x00525538 */
extern int g_msgGatewayAnswer; /* 0x00525578 */
extern int g_msgPing; /* 0x0052557c */
extern int g_msgObjectOwner; /* 0x00525580 */
extern int g_msgRefused; /* 0x00525584 */
extern int g_msgClientAddress; /* 0x00525588 */
extern int g_msgName; /* 0x0052558c */
extern int g_msgFragment; /* 0x00525590 */
extern int g_msgUpdateObject; /* 0x00525594 */
extern int g_msgCreateObject; /* 0x00525598 */
extern int g_msgCloseStream; /* 0x0052559c */
extern int g_msgTime; /* 0x005255a0 */
extern int g_msgAskJoin; /* 0x005255a4 */
extern int g_msgServerKey; /* 0x005255a8 */
extern int g_msgWelcome; /* 0x005255ac */
extern int g_msgDeleteObject; /* 0x005255b0 */
extern int g_msgAskOwner; /* 0x005255b4 */
extern int g_msgFreeOwner; /* 0x005255b8 */
extern int g_msgStream; /* 0x005255bc */
extern int g_msgRange; /* 0x005255c0 */
extern int g_msgKey; /* 0x005255c4 */
extern int g_msgDisconnect; /* 0x005255c8 */
extern int g_msgLeave; /* 0x005255cc */
extern int g_msgGateway; /* 0x005255d0 */
extern int g_msgStatus; /* 0x005255d4 */
extern int g_msgAddress; /* 0x005255d8 */
extern int g_msgClientLeft; /* 0x005255dc */
extern int g_msgJoin; /* 0x005255e0 */
extern int g_msgState; /* 0x005255e4 */
extern int g_msgJoinOrder; /* 0x005255e8 */

/* functions */
extern int RtRandomStart(void); /* 0x0037cf40 */
extern u8 NextSequence(void); /* 0x0038d1f8 */
extern void InitRanges(void); /* 0x00395018 */
extern int FindRange(ObjectRange **out, u32 conn, u32 index); /* 0x00395060 */
extern int GetClientObjects(int *out, u32 conn, u32 index); /* 0x003950c8 */
extern ObjectRange *CreateRange(u32 conn, u32 index); /* 0x003951a8 */
extern void DeleteRange(u32 conn, u32 index); /* 0x00395258 */
extern void DeleteRanges(u32 conn); /* 0x003952c0 */
extern void DeleteAllRanges(void); /* 0x00395328 */
extern void FreeRangeTable(void); /* 0x00395378 */
extern void MarkRange(ObjectRange *r); /* 0x003953a8 */
extern int SendRange(u32 conn, int target); /* 0x00395488 */
extern void StartRange(u32 conn, u32 index); /* 0x003955c0 */
extern void ReceiveRange(u32 conn, u32 index); /* 0x00395658 */
extern int SetNextObject(u32 object); /* 0x00395748 */
extern void FreeRange(u32 conn, u32 index); /* 0x00395810 */
extern int ChooseMaster(u32 conn, u32 index, int *out); /* 0x00395b08 */
extern void SendState(u32 conn, int target); /* 0x00395c40 */
extern int CountObjects(u16 *out); /* 0x00395dc8 */
extern u16 GetConnectionHandle(int conn); /* 0x00396028 */
extern void SetTime(int value); /* 0x00396b08 */
extern void *RtMalloc(u32 size); /* 0x00396b18 */
extern void RtFree(void *pointer); /* 0x00396b58 */
extern int StringToIp(u8 *out, char *text); /* 0x00396bc8 */
extern int IpToString(char *out, u8 *ip); /* 0x00396c88 */
extern int GetOutsideIp(char *out); /* 0x00396cd0 */
extern void ClientJoined(u32 conn, u32 index, char *ip); /* 0x00396e58 */
extern int GetSenderIp(void *out); /* 0x00397208 */
extern MsgInfo *GetMsgInfo(u32 msgClass, u32 msgType); /* 0x00397238 */
extern int GetObject(Object **out, u32 index); /* 0x00397270 */
extern int FindPoolItem(PoolItem **out, u32 index); /* 0x003972b8 */
extern int GetPoolItem(u32 index, PoolItem **out); /* 0x00397300 */
extern int GetRtTime(int *out); /* 0x003973d0 */
extern int GetTime(int *out); /* 0x00397410 */
extern int GetMaster(int *out, u32 conn); /* 0x00397438 */
extern int CountClients(int *out, u32 conn); /* 0x00397508 */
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
extern int InitInitParams(InitParams *p); /* 0x00399490 */
extern int Init(InitParams *p, InitResult *result); /* 0x003994d8 */
extern void ConnectDone(u32 conn, int index, u8 ok, ConnectEvent event); /* 0x00399bd8 */
extern int InitConnectParams(ConnectParams *p); /* 0x0039a040 */
extern int Connect(ConnectParams *p, Result *result); /* 0x0039a0a0 */
extern int InitNatParams(NatParams *p); /* 0x0039acc8 */
extern int RequestNat(NatParams *p, Result *result); /* 0x0039ad08 */
extern int InitPeerParams(PeerParams *p); /* 0x0039ae38 */
extern int AcceptPeer(PeerParams *p, Result *result); /* 0x0039ae78 */
extern int AddPeer(PeerParams *p, Result *result); /* 0x0039af68 */
extern int SetReady(u32 conn, int ready); /* 0x0039b2e8 */
extern int LeaveObjects(u32 conn); /* 0x0039b840 */
extern void PingClient(u32 index); /* 0x0039bb68 */
extern int UpdateNetwork(void); /* 0x0039e778 */
extern int Disconnect(u32 conn); /* 0x0039ea30 */
extern int Shutdown(void); /* 0x0039ec40 */
extern u8 GetClientPath(u32 conn, u32 index); /* 0x0039ee90 */
extern void SetClientPath(u32 conn, u32 index, u8 path); /* 0x0039ef10 */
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
extern int IsClientIndex(u32 index); /* 0x003a0f30 */
extern u8 ClientIndexByte(int index); /* 0x003a0f38 */
extern int ReserveObjects(int count); /* 0x003a0f68 */
extern int FindFreePoolItems(int count); /* 0x003a1060 */
extern int OnStatus(int conn, int context, int from, StatusMessage *m); /* 0x003a1150 */
extern int OnKey(int conn, int context, int from, KeyMessage *m); /* 0x003a1210 */
extern int OnDisconnect(int conn, int context, int from, LeaveMessage *m); /* 0x003a1350 */
extern int OnName(int conn, int context, int from, char *name); /* 0x003a1468 */
extern int OnLeave(int conn, int context, int from, LeaveObjectsMessage *m); /* 0x003a14d8 */
extern int OnRange(int conn, int context, int from, RangeMessage *m); /* 0x003a1520 */
extern int OnTime(int conn, int context, int from, TimeMessage *m); /* 0x003a1670 */
extern int OnGateway(int conn, int context, int from, GatewayMessage *m); /* 0x003a16d8 */
extern int OnGatewayAnswer(int conn, int context, int from, GatewayAnswer *m); /* 0x003a1870 */
extern int OnServerKey(int conn, int context, int from, ServerKeyMessage *m); /* 0x003a18d8 */
extern int OnAskJoin(int conn, int context, int from, AskJoinMessage *m); /* 0x003a18e0 */
extern int OnWelcome(int conn, int context, int from, WelcomeMessage *m); /* 0x003a1918 */
extern int OnPing(int conn, int context, int from, PingMessage *m); /* 0x003a1ad0 */
extern int OnFragment(int conn, int context, int from, FragmentHeader *m); /* 0x003a1ce8 */
extern int OnDeleteObject(int conn, int context, int from, ObjectMessage *m); /* 0x003a1e78 */
extern int OnAskOwner(int conn, int context, int from, ObjectMessage *m); /* 0x003a1ea0 */
extern int OnObjectOwner(int conn, int context, int from, OwnerMessage *m); /* 0x003a1fc0 */
extern int OnFreeOwner(int conn, int context, int from, ObjectMessage *m); /* 0x003a2028 */
extern int OnCreateObject(int conn, int context, int from, CreateMessage *m); /* 0x003a2088 */
extern int OnUpdateObject(int conn, int context, int from, UpdateMessage *m); /* 0x003a24b0 */
extern int OnStream(int conn, int context, int from, StreamMessage *m); /* 0x003a2690 */
extern int OnCloseStream(int conn, int context, int from, CloseStreamMessage *m); /* 0x003a2998 */
extern int OnClientAddress(int conn, int context, int from, ClientMessage *m); /* 0x003a2af0 */
extern int OnAddress(int conn, int context, int from, AddressMessage *m); /* 0x003a30d8 */
extern int OnRefused(int conn, int context, int from, RefusedMessage *m); /* 0x003a3578 */
extern int OnClientLeft(int conn, int context, int from, ClientLeftMessage *m); /* 0x003a36f0 */
extern int OnJoin(int conn, int context, int from, JoinMessage *m); /* 0x003a3878 */
extern int OnState(int conn, int context, int from, StateMessage *m); /* 0x003a3980 */
extern int OnJoinOrder(int conn, int context, int from, JoinOrderMessage *m); /* 0x003a3b10 */
extern void SetClientState(int conn, int client, int numObjects, int numStreams); /* 0x003a3c00 */
extern void RegisterMessages(void); /* 0x003a3e80 */
extern void ClientWelcome(u32 conn, int client, int numObjects, int numStreams); /* 0x003a49d8 */
extern void SetPathOfSender(u32 conn, int client); /* 0x003a4c90 */
extern void ConnectBack(int local, int outside, u16 localPort, u16 outsidePort); /* 0x003a4dd8 */
extern int ClientGetFullAddress(ClientMessage *out, u32 conn, int client); /* 0x003a4f00 */
extern int ReassemblyFind(int conn, int client, FragmentHeader *header, Reassembly **out); /* 0x003a5028 */
extern int ReassemblyUpdate(void); /* 0x003a5320 */
extern int ReassemblyClear(void); /* 0x003a5410 */
extern int MsgTypeBegin(void); /* 0x003a5440 */
extern int MsgTypeAddField(void *base, void *field, int size, int count); /* 0x003a5468 */
extern int MsgTypeEnd(int *type, int msgClass, void *handler); /* 0x003a5998 */
#endif
