/* psx_network.h - the PS2's network (TU PSXNetwork.cpp, 0x302f70-0x304bcf),
 * for the curated TUs: PSXNetwork, the base of the game's QuadzillaNetwork -
 * the IOP modules for i.LINK (direct, NETMODE_NONE) or the network adaptor
 * (ethernet, modem; NETMODE_ONLINE / NETMODE_LAN), the network
 * configurations of the memory card (EzNetCnf), the connection (EzNetCtl),
 * libnet's set-up, the i.LINK packets' receive thread and ring; NetTimer,
 * a countdown the network pages use.
 */
#ifndef CURATED_PSX_NETWORK_H
#define CURATED_PSX_NETWORK_H

#include "curated/game_object.h"

/* a countdown (0x18 B) */
typedef struct NetTimer {
    float       remaining;          /* +0x00 s */
    u8          pad04[4];
    u64         lastMs;             /* +0x08 the clock (ms) at the last tick */
    u8          running;            /* +0x10 started, not expired yet */
    u8          pad11[7];
} NetTimer;

/* the connection's status (EzNetCtl's, 0x110 B, 64-aligned) */
typedef struct PSXNetStatus {
    u8          pad0[8];
    s32         link;               /* +0x08 1 a physical link, 0 none */
    s32         state;              /* +0x0c PSXNET_LINK_* */
    char        message[0x100];     /* +0x10 */
} PSXNetStatus;

#define PSXNET_LINK_UP          3
#define PSXNET_LINK_FAILED      5

/* a configuration's settings (EzNetCnf's, 0x1340 B) */
typedef struct PSXNetConfig {
    u8          pad0[0xe00];
    char        vendor[0x50c];      /* +0xe00 "SCE": the network adaptor */
    s32         type;               /* +0x130c 2: a modem's (dial-up) */
    u8          pad1310[0x15];
    u8          pppoe;              /* +0x1325 not 0 / 0xff: PPPoE */
    u8          pad1326[0x1a];
} PSXNetConfig;

/* a configuration's names (0x68 B) */
typedef struct PSXNetConfigName {
    u8          pad0[0x28];
    char        name[0x20];         /* +0x28 */
    char        hardware[0x20];     /* +0x48 */
} PSXNetConfigName;

#define PSXNET_CONFIGS          6

/* PSXNetwork (vtable 0x45f910 : GameObject, 0x7a80 B) */
typedef struct PSXNetwork {
    GameObject  base;               /* +0x0000 */
    NetTimer    timer;              /* +0x0030 the connection's (60 s; a modem's 120) */
    s32         cnf;                /* +0x0048 EzNetCnf_Init's (0: not yet) */
    s32         ctl;                /* +0x004c EzNetCtl_Init's */
    s32         state;              /* +0x0050 PSXNET_STATE_* */
    s32         error;              /* +0x0054 the failure's (1 no link, 2 timeout,
                                       3 no modules, 4 refused); 0 up */
    PSXNetStatus *status;           /* +0x0058 */
    u8          flags;              /* +0x005c PSXNETF_* */
    u8          pad5d[3];
    s32         mode;               /* +0x0060 NETMODE_* */
    s32         device;             /* +0x0064 PSXNET_DEVICE_* the module loaded */
    u8          pad68[4];
    s32         field_6c;           /* +0x006c SetMode's */
    s32         field_70;           /* +0x0070 */
    s32         field_74;           /* +0x0074 */
    u8         *rpcBuffer;          /* +0x0078 libnet's (0x80 B) */
    s32         field_7c;           /* +0x007c */
    u8          pad80[0x100];
    s32         field_180;          /* +0x0180 1 */
    s32         field_184;          /* +0x0184 1 */
    s32         result;             /* +0x0188 libnet's last answer */
    s32         field_18c;          /* +0x018c 1 */
    u8          field_190;          /* +0x0190 0 */
    u8          pad191[0x1f];
    char        localAddr[0x20];    /* +0x01b0 "0.0.0.0" */
    char        p2pName[0x24];      /* +0x01d0 "P2PMode" */
    u8          libnetA[0x100];     /* +0x01f4 libnet's interface block */
    u8          libnetB[0x10];      /* +0x02f4 */
    s32         link;               /* +0x0304 PSXNET_DEVICE_* of the configuration used */
    s32         field_308;          /* +0x0308 1 */
    u8          pad30c[0x34];
    PSXNetConfig configs[PSXNET_CONFIGS]; /* +0x0340 ReadConfigs' */
    PSXNetConfigName names[PSXNET_CONFIGS]; /* +0x76c0 */
    s32         configUsed[PSXNET_CONFIGS]; /* +0x7930 */
    s32         defaultConfig;      /* +0x7948 the list's (-1) */
    s32         selected;           /* +0x794c Connect's (-1) */
    s32         configCount;        /* +0x7950 */
    char        statusText[0x100];  /* +0x7954 the connection's, each Tick */
    u8          pad7a54[0x2c];
} PSXNetwork;

/* PSXNetwork.state */
#define PSXNET_STATE_IDLE       0
#define PSXNET_STATE_READY      2       /* Start: the modules loaded */
#define PSXNET_STATE_DOWN       7       /* failed or disconnected (error) */
#define PSXNET_STATE_CLOSING    8
#define PSXNET_STATE_LINKED     9
#define PSXNET_STATE_UP         10
#define PSXNET_STATE_CONNECTING 11

/* PSXNetwork.flags */
#define PSXNETF_INET            0x01    /* INET, NETCNF, INETCTL loaded */
#define PSXNETF_MODULES         0x02    /* the network adaptor's set up (Start 1/2) */
#define PSXNETF_ILINK           0x04    /* ILINK, ILSOCK, ILINKDRV loaded */
#define PSXNETF_UP              0x08    /* connected (i.LINK: the receive thread runs) */
#define PSXNETF_DEVICE          0x10    /* the device's module loaded */

/* the devices */
#define PSXNET_DEVICE_USB       0       /* AN986 */
#define PSXNET_DEVICE_SMAP      2       /* the network adaptor's ethernet */
#define PSXNET_DEVICE_MODEM     3       /* PPP over the adaptor's serial port */

/* the i.LINK packets (0x102 B read; a 8 B header, its first word the size) */
#define NET_PACKET_SIZE         0x102
#define NET_PACKET_SLOTS        16

extern s32   g_netHandleA;                      /* 0x004a9a10 (-1) */
extern s32   g_netHandle;                       /* 0x004a9a18 (-1) */
extern u32   g_netLocalInfo[2];                 /* 0x004aba88 NetRpc_GetInfo's */
extern void (*g_netPacketHandler)(void);        /* 0x004acaf8 a packet's (NULL: queued) */
extern s32   g_netSendSocket;                   /* 0x004aec68 the broadcast socket */
extern s32   g_netRecvStatus;                   /* 0x004aec80 */
extern u8    g_netRecvPacket[];                 /* 0x004aec90 */

NetTimer *NetTimer_ctor(NetTimer *self);                                        /* 0x00302fa0 */
void  NetTimer_Start(NetTimer *self, float seconds);                            /* 0x003030a0 */
void  NetTimer_Tick(NetTimer *self, float dt);                                  /* 0x003031a0 */
void  NetTimer_Update(NetTimer *self);                                          /* 0x003032b0 */
int   NetTimer_Expired(NetTimer *self);                                         /* 0x003033e0 */
PSXNetwork *PSXNetwork_ctor(PSXNetwork *self, int active);                      /* 0x00303420 */
PSXNetwork *PSXNetwork_dtor(PSXNetwork *self, short flag);                      /* 0x003035e0 */
void  PSXNetwork_LoadInet(PSXNetwork *self);                                    /* 0x00303660 */
void  PSXNetwork_LoadILink(void);                                               /* 0x003036f0 */
int   PSXNetwork_LoadDevice(PSXNetwork *self, s32 device, const PSXNetConfig *config); /* 0x00303730 */
void  PSXNetwork_Start(PSXNetwork *self, s32 mode);                             /* 0x00303950 */
void  PSXNetwork_ExitEz(PSXNetwork *self);                                      /* 0x00303a80 */
s32   PSXNetwork_ReadConfigs(PSXNetwork *self, const char *device);             /* 0x00303b00 */
int   PSXNetwork_Connect(PSXNetwork *self, s32 config);                         /* 0x00303d20 */
void  PSXNetwork_TickConnecting(PSXNetwork *self, float dt, char *text);        /* 0x00304050 */
void  PSXNetwork_Disconnect(PSXNetwork *self);                                  /* 0x00304150 */
void  PSXNetwork_TickClosing(PSXNetwork *self);                                 /* 0x00304230 */
void  PSXNetwork_SetMode(PSXNetwork *self, s32 a1);                             /* 0x003042a0 */
int   PSXNetwork_Open(PSXNetwork *self, s32 appId, s32 players);                /* 0x00304320 */
int   PSXNetwork_Close(PSXNetwork *self);                                       /* 0x003043b0 */
u8   *PSXNetwork_RpcBuffer(PSXNetwork *self, s32 appId);                        /* 0x003043c0 */
int   PSXNetwork_HaveRpcBuffer(void);                                           /* 0x00304450 */
int   PSXNetwork_InitRpcBuffer(PSXNetwork *self, s32 appId);                    /* 0x00304460 */
int   PSXNetwork_Tick(PSXNetwork *self, float dt);                              /* 0x00304470 */
int   PSXNetwork_UsesPppoe(PSXNetwork *self);                                   /* 0x003045c0 */
void  PSXNetwork_PeerAddress(PSXNetwork *self, s32 handle);                     /* 0x00304630 */
int   PSXNetwork_Resolve(PSXNetwork *self, const char *host, void *addr);       /* 0x00304660 */
s32   Net_PopPacket(void *dst, s32 n);                                          /* 0x00304710 */
void  Net_HoldPackets(s32 hold);                                                /* 0x003047e0 */
void  Net_PeekPacket(void *dst);                                                /* 0x00304820 */
void  Net_StartRecv(void);                                                      /* 0x00304900 */
void  Net_StopRecv(void);                                                       /* 0x00304b70 */

#endif /* CURATED_PSX_NETWORK_H */
