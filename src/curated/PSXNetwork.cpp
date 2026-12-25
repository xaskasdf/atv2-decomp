/* PSXNetwork.cpp - curated reconstruction of TU "PSXNetwork.cpp"
 * (0x302f70-0x304bcf, its name at 0x43cfe8): PSXNetwork (curated/
 * psx_network.h), the base of the game's QuadzillaNetwork - the IOP
 * modules for i.LINK or the network adaptor, the memory card's network
 * configurations (EzNetCnf), the connection (EzNetCtl) and its status,
 * libnet's set-up with the game's allocator, a host name's lookup; the
 * i.LINK packets read by a thread into a ring of 16; and NetTimer, the
 * network pages' countdown.
 * SimpleFollowCam.cpp ends before it; QuadzillaNetwork.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/psx_network.h"
#include "curated/vtables.h"
#include "curated/memory_pool.h"        /* Mem_Calloc */
#include "curated/psx_render.h"         /* Mem_*, memset, memcpy, strcpy */

extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */
extern void  FlushCache(int mode);                                              /* 0x0035a420 */
extern "C" int   strncmp(const char *a, const char *b, u32 n);                     /* 0x0036ffa8 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                       /* 0x00370160 */
extern int   LoadModule(const char *name);                                      /* 0x00333c80 */
extern int   LoadModuleArgs(const char *name, s32 argLen, const char *args,
                            int *result);                                       /* 0x00333bf0 */

/* the kernel's threads */
typedef struct ThreadParam {
    int         status;             /* +0x00 */
    void      (*entry)(void *);     /* +0x04 */
    void       *stack;              /* +0x08 */
    int         stackSize;          /* +0x0c */
    void       *gpReg;              /* +0x10 */
    int         initPriority;       /* +0x14 */
    int         currentPriority;    /* +0x18 */
    u32         attr;               /* +0x1c */
    u32         option;             /* +0x20 */
    int         waitType;           /* +0x24 */
    int         waitId;             /* +0x28 */
    int         wakeupCount;        /* +0x2c */
} ThreadParam;

extern int   CreateThread(ThreadParam *param);                                  /* 0x00359fa0 */
extern int   DeleteThread(int tid);                                             /* 0x00359fb0 */
extern int   StartThread(int tid, void *arg);                                   /* 0x00359fc0 */
extern int   TerminateThread(int tid);                                          /* 0x00359ff0 */
extern int   ChangeThreadPriority(int tid, int priority);                       /* 0x0035a030 */
extern int   GetThreadId(void);                                                 /* 0x0035a090 */
extern char  _gp[];

/* the i.LINK sockets (NetRpc.cpp) */
extern int   NetRpc_Init(s32 arg0, s32 arg1);                                   /* 0x001cbe10 */
extern int   NetRpc_StatusFlags(void);                                          /* 0x001cc220 */
extern void  NetRpc_Exit(void);                                                 /* 0x001cc230 */
extern int   NetRpc_Socket(s32 domain, s32 type, s32 protocol);                 /* 0x001cc280 */
extern int   NetRpc_Close(s32 s);                                               /* 0x001cc300 */
extern int   NetRpc_BindSocket(s32 s, const void *addr, s32 len);               /* 0x001cc370 */
extern int   NetRpc_Connect(s32 s, const void *addr, s32 len);                  /* 0x001cc400 */
extern int   NetRpc_Recv(s32 s, void *buf, s32 max, s32 flags);                 /* 0x001cc6c0 */
extern int   NetRpc_GetInfo(void *out);                                         /* 0x001cc7c0 */

/* the SDK's network libraries (names ours, from their use) */
extern int   EzNetCnf_Init(void);                                               /* 0x003b1fc8 */
extern int   EzNetCnf_Exit(void);                                               /* 0x003b2090 */
extern int   EzNetCnf_GetCombinationList(const char *device, void *list);      /* 0x003b21d8 */
extern void *EzNetCnf_GetCombination(void *list, s32 n);                        /* 0x003b2298 */
extern int   EzNetCnf_GetProperties(const char *device, const char *name, void *data); /* 0x003b2460 */
extern int   EzNetCtl_Init(void);                                               /* 0x003b2538 */
extern int   EzNetCtl_Exit(void);                                               /* 0x003b2600 */
extern int   EzNetCtl_UpInterface(void *config);                                /* 0x003b2688 */
extern int   EzNetCtl_GetStatus(PSXNetStatus *status);                          /* 0x003b2870 */
extern int   EzNetCtl_StartEvents(int a0);                                      /* 0x003b2988 */
extern void  EzNetCtl_DownInterface(int mode);                                  /* 0x003b2a00 */
extern void  Libnet_SetRpcBuffers(void *a, void *b);                            /* 0x003858a0 */
extern int   Libnet_PeerInfo(s32 handle, s32 *a, s32 *b, s32 *c, s32 *d);       /* 0x00396690 */
extern void  Libnet_SetAllocator(void *(*alloc)(u32), void (*release)(void *)); /* 0x00396ba0 */
extern int   Libnet_InitInterface(void *block);                                 /* 0x003975a8 */
extern int   Libnet_InitPeers(void *block);                                     /* 0x003976d8 */
extern void  Libnet_InitParams(void *params);                                  /* 0x00399490 */
extern int   Libnet_Init(void *params, void *out);                              /* 0x003994d8 */
extern int   Libnet_Exit(void);                                                 /* 0x0039ec40 */
extern void  sceSifMInitRpc(int mode);                                             /* 0x00363d28 */
extern void  Dns_Open(void *ctx, s32 a1, s32 a2, s32 a3);                       /* 0x0037b030 */
extern void  Dns_Lookup(void *ctx, void *req, s32 a2, void *tmp, const char *host, s32 timeout,
                        s32 retries);                                           /* 0x0037a460 */
extern void  Dns_Read(void *ctx, void *req, void *out, s32 size, void *tmp);   /* 0x0037a508 */
extern void  Dns_Close(void *ctx);                                              /* 0x0037b0f0 */

static const char kFile[] = "PSXNetwork.cpp";

#define PSXNETWORK_VTABLE       (PSXNetwork_vtable)
#define T0_COUNT                (*(volatile u32 *)0x10000000)

/* an i.LINK socket address (0x10 B) */
typedef struct NetAddr {
    u8          len;                /* +0x0 0x10 */
    u8          family;             /* +0x1 0x3c */
    u16         port;               /* +0x2 */
    u32         addr;               /* +0x4 */
    u32         pad[2];
} NetAddr;

/* the TU's data */
static char  s_peerSlots[9][0x10];              /* 0x004a9960 the peers' (strings); [0] cleared as a word */
static s32   s_peerIds[8];                      /* 0x004a99f0 -1 */
s32          g_netHandleA;                      /* 0x004a9a10 (-1) */
s32          g_netHandle;                       /* 0x004a9a18 (-1) */
static s32   s_netHandleB;                      /* 0x004a9a20 (-1) */
static u8    s_dns[0x40];                       /* 0x004a9a40 */
static u8    s_dnsRequest[0x40];                /* 0x004a9a80 */
static u32   s_localAddr[2];                    /* 0x004aba80 g_netLocalInfo byte-swapped */
u32          g_netLocalInfo[2];                 /* 0x004aba88 */
static int   s_recvThread;                      /* 0x004aba98 */
static int   s_mainThread;                      /* 0x004abaa0 */
static NetAddr s_bindAddr;                      /* 0x004abab0 */
static NetAddr s_addrB;                         /* 0x004abac0 (not used) */
static NetAddr s_broadcastAddr;                 /* 0x004abad0 */
static u8    s_packets[NET_PACKET_SLOTS][0x100]; /* 0x004abae0 */
static s32   s_writeIndex;                      /* 0x004acae0 */
static s32   s_readIndex;                       /* 0x004acae8 */
static s32   s_packetCount;                     /* 0x004acaf0 */
void       (*g_netPacketHandler)(void);         /* 0x004acaf8 */
static ThreadParam s_recvThreadParam;           /* 0x004acb00 */
static u8    s_recvStack[0x2000];               /* 0x004acb30 */
s32          g_netSendSocket;                   /* 0x004aec68 */
static s32   s_socketB;                         /* 0x004aec70 */
static s32   s_recvSocket;                      /* 0x004aec78 */

/* the ms clock: timer 0 counts at 576 kHz, 0xe100 a wrap (inlined; as
   Game.cpp's) */
static inline u32 Timer_Ms(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (u32)((float)(n * 57600 + c) * 0.0017361111f);
}

static inline u32 Swap32(u32 v)
{
    return (v >> 8 & 0xff00) | (v & 0xff00) << 8 | v << 24 | v >> 24;
}

/* 0x00302f70 (24 B) libnet's allocator: zeroed */
static void *PSXNetwork_Alloc(u32 size)
{
    return Mem_Calloc(1, size, kFile, 44);
}

/* 0x00302f90 (16 B) */
static void PSXNetwork_Free(void *p)
{
    Mem_Free(p, kFile, 57);
}

/* 0x00302fa0 (248 B) stopped at 0 */
NetTimer *NetTimer_ctor(NetTimer *self)
{
    self->remaining = 0.0f;
    self->lastMs = Timer_Ms();
    self->running = 0;
    return self;
}

/* 0x003030a0 (248 B) seconds from now */
void NetTimer_Start(NetTimer *self, float seconds)
{
    self->running = 1;
    self->remaining = seconds;
    self->lastMs = Timer_Ms();
}

/* 0x003031a0 (268 B) dt counted off (while not below 0) */
void NetTimer_Tick(NetTimer *self, float dt)
{
    if (self->remaining >= 0.0f)
        self->remaining -= dt;
    self->lastMs = Timer_Ms();
}

/* 0x003032b0 (292 B) the time since the last tick counted off */
void NetTimer_Update(NetTimer *self)
{
    s64 now = Timer_Ms();

    self->remaining -= ((float)now - (float)(s64)self->lastMs) / 1000.0f;
    self->lastMs = now;
}

/* 0x003033e0 (64 B) running and down to 0: stopped (at 0). Whether */
int NetTimer_Expired(NetTimer *self)
{
    if (self->running) {
        if (self->remaining <= 0.0f) {
            self->running = 0;
            self->remaining = 0.0f;
            return 1;
        }
        return 0;
    }
    return 0;
}

/* 0x00303420 (440 B) nothing loaded; the TU's peer tables cleared */
PSXNetwork *PSXNetwork_ctor(PSXNetwork *volatile self, int active)
{
    s32 i;

    GameObject_ctor(&self->base, active);
    self->base.vptr = PSXNETWORK_VTABLE;
    NetTimer_ctor(&self->timer);
    *(s32 *)s_peerSlots[0] = 0;
    g_netHandleA = -1;
    g_netHandle = -1;
    s_netHandleB = -1;
    for (i = 1; i < 9; i++) {
        s_peerSlots[i][0] = 0;
        s_peerIds[i - 1] = -1;
    }
    self->cnf = 0;
    self->ctl = 0;
    SBIT_OF(self->flags, 0, 1) = 0;
    SBIT_OF(self->flags, 0, 2) = 0;
    SBIT_OF(self->flags, 0, 0) = 0;
    SBIT_OF(self->flags, 0, 4) = 0;
    SBIT_OF(self->flags, 0, 3) = 0;
    self->state = PSXNET_STATE_IDLE;
    self->error = 0;
    self->rpcBuffer = NULL;
    self->status = NULL;
    self->defaultConfig = -1;
    self->selected = -1;
    self->configCount = 0;
    return self;
}

/* 0x003035e0 (124 B) */
PSXNetwork *PSXNetwork_dtor(PSXNetwork *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PSXNETWORK_VTABLE;
        if (self->status != NULL)
            Mem_Free(self->status, kFile, 155);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00303660 (140 B) the network stack's modules (once) */
void PSXNetwork_LoadInet(PSXNetwork *self)
{
    if (!(SBIT_OF(self->flags, 0, 0))) {
        LoadModule("INET.IRX");
        LoadModuleArgs("NETCNF.IRX", 0x54, "icon=cdrom0:\\NETCONF\\SETAPP\\SYS_NET.ICO;1\0"
                       "iconsys=cdrom0:\\NETCONF\\SETAPP\\ICON.SYS;1", NULL);
        LoadModuleArgs("INETCTL.IRX", 0x12, "-verbose\0-no_auto", NULL);
        SBIT_OF(self->flags, 0, 0) = 1;
    }
}

/* 0x003036f0 (56 B) i.LINK's modules */
void PSXNetwork_LoadILink(void)
{
    LoadModule("ILINK.IRX");
    LoadModule("ILSOCK.IRX");
    LoadModule("ILINKDRV.IRX");
}

/* 0x00303730 (540 B) device's module (the modem's PPP and serial port;
   ethernet over SMAP or USB, with PPPoE once when the configuration says
   so), then the RPC and libnet modules. Whether loaded (once) */
int PSXNetwork_LoadDevice(PSXNetwork *self, s32 device, const PSXNetConfig *config)
{
    static s32 s_pppoeLoaded = 0;       /* 0x004aba90 (guard 0x00461684 in gp) */

    if SBIT_OF(self->flags, 0, 4)
        return 1;
    if (!SBIT_OF(self->flags, 0, 0))
        return 0;
    if (device == PSXNET_DEVICE_MODEM) {
        if (LoadModule("PPP.IRX") < 0)
            return 0;
        switch (device) {
        case PSXNET_DEVICE_MODEM:
            if (LoadModuleArgs("SPDUART.IRX", 0x24, "dial=cdrom0:\\NETCONF\\DIAL_SPD.CNF;1", NULL) < 0)
                return 0;
            break;
        default:
            return 0;
        }
    } else if (device == PSXNET_DEVICE_USB || device == PSXNET_DEVICE_SMAP) {
        switch (device) {
        case PSXNET_DEVICE_USB:
            if (LoadModule("AN986.IRX") < 0)
                return 0;
            break;
        case PSXNET_DEVICE_SMAP:
            if (LoadModule("SMAP.IRX") < 0)
                return 0;
            break;
        default:
            return 0;
        }
        if (config->pppoe != 0 && (u8)config->pppoe != 0xff && s_pppoeLoaded == 0) {
            if (LoadModule("PPP.IRX") < 0)
                return 0;
            if (LoadModule("PPPOE.IRX") < 0)
                return 0;
            s_pppoeLoaded = 1;
        }
    } else {
        return 0;
    }
    if (LoadModule("MSIFRPC.IRX") < 0)
        return 0;
    if (LoadModule("LIBNETB.IRX") < 0)
        return 0;
    self->device = device;
    SBIT_OF(self->flags, 0, 4) = 1;
    return 1;
}

/* 0x00303950 (296 B) mode's set-up: the network adaptor's stack and the
   EzNetCnf/EzNetCtl libraries (and the status buffer), or i.LINK's
   modules; ready */
void PSXNetwork_Start(PSXNetwork *self, s32 mode)
{
    if (mode == 1 || mode == 2) {
        if (!(SBIT_OF(self->flags, 0, 1))) {
            PSXNetwork_LoadInet(self);
            SBIT_OF(self->flags, 0, 1) = 1;
        }
        if (self->cnf == 0) {
            LoadModule("EZNETCNF.IRX");
            self->cnf = EzNetCnf_Init();
        }
        if (self->ctl == 0) {
            LoadModule("EZNETCTL.IRX");
            self->ctl = EzNetCtl_Init();
        }
        if (self->status == NULL)
            self->status = (PSXNetStatus *)Mem_AllocAligned(0x40, 0x110, kFile, 422);
    } else if (mode == 0 && !(SBIT_OF(self->flags, 0, 2))) {
        PSXNetwork_LoadILink();
        SBIT_OF(self->flags, 0, 2) = 1;
    }
    self->state = PSXNET_STATE_READY;
    self->mode = mode;
}

/* 0x00303a80 (120 B) the network adaptor's: the Ez libraries shut down */
void PSXNetwork_ExitEz(PSXNetwork *self)
{
    switch (self->mode) {
    case 1:
    case 2:
        if (self->cnf != 0)
            self->cnf = EzNetCnf_Exit();
        if (self->ctl != 0)
            self->ctl = EzNetCtl_Exit();
        break;
    case 0:
        break;
    }
}

/* 0x00303b00 (540 B) device's configurations (the memory card's) read
   into configs/names - all six of a full list. Their count */
s32 PSXNetwork_ReadConfigs(PSXNetwork *self, const char *device)
{
    s32 *list;
    u8 *data;
    u8 *c;
    s32 n;
    s32 i;

    FlushCache(0);
    list = (s32 *)Mem_AllocAligned(0x40, 0x440, kFile, 456);
    n = EzNetCnf_GetCombinationList(device, list);
    if (n < 1) {
        self->configCount = 0;
    } else {
        FlushCache(0);
        data = (u8 *)Mem_AllocAligned(0x40, 0x1340, kFile, 479);
        self->defaultConfig = list[1];
        for (i = 0; i < PSXNET_CONFIGS; i++) {
            memset(&self->configs[i], 0, 0x1340);
            memset(&self->names[i], 0, 0x68);
            self->configUsed[i] = 0;
        }
        if (n == PSXNET_CONFIGS) {
            for (i = 0; i < list[0]; i++) {
                if (*(s32 *)((u8 *)list + 0x30 + i * 0x68) == 0)
                    continue;
                FlushCache(0);
                c = (u8 *)EzNetCnf_GetCombination(list, i + 1);
                FlushCache(0);
                if (c != NULL) {
                    EzNetCnf_GetProperties(device, (const char *)c + 8, data);
                    memcpy(&self->configs[i], data, 0x1340);
                    memcpy(&self->names[i], c, 0x68);
                    self->configUsed[i] = 1;
                }
            }
        }
        Mem_Free(data, kFile, 515);
        self->configCount = n;
    }
    Mem_Free(list, kFile, 519);
    return n;
}

/* 0x00303d20 (804 B) connected: i.LINK - the socket library up (once),
   the local address, the receive thread; the adaptor - configuration
   config's device loaded and the interface brought up (60 s to connect,
   a modem 120). Whether started (else down, with the error) */
int PSXNetwork_Connect(PSXNetwork *self, s32 config)
{
    u8 *data;
    float timeout;
    s32 device;
    u8 pppoe;

    if (self->mode == 1 || self->mode == 2) {
        if (SBIT_OF(self->flags, 0, 1)) {
            self->selected = config;
            data = (u8 *)Mem_AllocAligned(0x40, 0x1340, kFile, 530);
            device = -1;
            EzNetCtl_DownInterface(0);
            self->state = PSXNET_STATE_DOWN;
            self->error = 0;
            if (self->configUsed[config] == 0) {
                Mem_Free(data, kFile, 541);
                return 0;
            }
            if (self->configs[config].type == 2 && ((pppoe = self->configs[config].pppoe) == 0 || pppoe == 0xff)) {
                if (strncmp(self->configs[config].vendor, "SCE", 3) == 0)
                    device = PSXNET_DEVICE_MODEM;
                timeout = 120.0f;
            } else {
                if (strncmp(self->configs[config].vendor, "SCE", 3) == 0)
                    device = PSXNET_DEVICE_SMAP;
                else
                    device = PSXNET_DEVICE_USB;
                timeout = 60.0f;
            }
            self->link = device;
            FlushCache(0);
            memcpy(data, &self->configs[config], 0x1340);
            FlushCache(0);
            PSXNetwork_LoadDevice(self, device, (PSXNetConfig *)data);
            if (EzNetCtl_UpInterface(data) > 0) {
                EzNetCtl_StartEvents(0);
                NetTimer_Start(&self->timer, timeout);
                self->state = PSXNET_STATE_CONNECTING;
                Mem_Free(data, kFile, 580);
                return 1;
            }
            self->state = PSXNET_STATE_DOWN;
            self->error = 4;
            Mem_Free(data, kFile, 588);
        } else {
            self->state = PSXNET_STATE_DOWN;
            self->error = 3;
        }
        return 0;
    }
    if (self->mode == 0) {
        if (SBIT_OF(self->flags, 0, 2)) {
            if (!SBIT_OF(self->flags, 0, 3)) {
                if (NetRpc_Init(3, 0x102) != 0)
                    self->state = PSXNET_STATE_DOWN;
                NetRpc_GetInfo(g_netLocalInfo);
                g_netPacketHandler = NULL;
                s_localAddr[0] = Swap32(g_netLocalInfo[0]);
                s_localAddr[1] = Swap32(g_netLocalInfo[1]);
                Net_StartRecv();
                SBIT_OF(self->flags, 0, 3) = 1;
            }
            return 1;
        } else {
            self->state = PSXNET_STATE_DOWN;
            self->error = 3;
            return 0;
        }
    }
    return 0;
}

/* 0x00304050 (244 B) the connection's progress into text: no link or a
   failure down (1); up linked; out of time down (2) */
void PSXNetwork_TickConnecting(PSXNetwork *self, float dt, char *text)
{
    s32 state;

    EzNetCtl_GetStatus(self->status);
    NetTimer_Tick(&self->timer, dt);
    if (self->status->link == 0 || (state = self->status->state) == PSXNET_LINK_FAILED) {
        self->state = PSXNET_STATE_DOWN;
        self->error = 1;
        strncpy(text, "No Physical Link (Ethernet)", 0x100);
        return;
    }
    if (state == PSXNET_LINK_UP) {
        self->state = PSXNET_STATE_LINKED;
        SBIT_OF(self->flags, 0, 3) = 1;
    } else if (NetTimer_Expired(&self->timer)) {
        self->state = PSXNET_STATE_DOWN;
        self->error = 2;
    }
    strncpy(text, self->status->message, 0x100);
}

/* 0x00304150 (212 B) the adaptor's interface brought down (closing);
   i.LINK's thread and sockets stopped */
void PSXNetwork_Disconnect(PSXNetwork *self)
{
    s32 mode = self->mode;

    switch (mode) {
    case 0:
        if (!SBIT_OF(self->flags, 0, 2)) {
            self->state = PSXNET_STATE_IDLE;
        } else if (SBIT_OF(self->flags, 0, 3)) {
            Net_StopRecv();
            SBIT_OF(self->flags, 0, 3) = 0;
            PSXNetwork_ExitEz(self);
            self->state = PSXNET_STATE_DOWN;
        }
        break;
    case 1:
    case 2:
        if (!SBIT_OF(self->flags, 0, 1)) {
            self->state = PSXNET_STATE_IDLE;
        } else {
            EzNetCtl_DownInterface(0);
            self->state = PSXNET_STATE_CLOSING;
        }
        break;
    }
}

/* 0x00304230 (100 B) closing: down once the interface is */
void PSXNetwork_TickClosing(PSXNetwork *self)
{
    EzNetCtl_GetStatus(self->status);
    if (self->status->state == PSXNET_LINK_FAILED) {
        self->state = PSXNET_STATE_DOWN;
        SBIT_OF(self->flags, 0, 3) = 0;
        PSXNetwork_ExitEz(self);
    }
}

/* 0x003042a0 (124 B) the session's settings (a1; peer-to-peer at
   "0.0.0.0") */
void PSXNetwork_SetMode(PSXNetwork *self, s32 a1)
{
    *(s32 *)s_peerSlots[0] = 0;
    g_netHandle = -1;
    self->field_6c = a1;
    self->field_70 = 0;
    self->field_74 = 0;
    self->field_7c = 0;
    self->field_180 = 1;
    self->field_184 = 1;
    self->field_18c = 1;
    self->field_190 = 0;
    self->field_308 = 1;
    strcpy(self->localAddr, "0.0.0.0");
    strcpy(self->p2pName, "P2PMode");
}

/* 0x00304320 (136 B) libnet up for appId (the game's allocator; the RPC
   buffer); players is not used. 1 */
int PSXNetwork_Open(PSXNetwork *self, s32 appId, s32 players)
{
    s32 params[4];
    u8 out[0x20];

    Libnet_SetAllocator(PSXNetwork_Alloc, PSXNetwork_Free);
    Libnet_InitParams(params);
    params[2] = (s32)PSXNetwork_RpcBuffer(self, appId);
    params[1] = appId;
    self->result = Libnet_Init(params, out);
    self->result = Libnet_InitInterface(self->libnetA);
    self->result = Libnet_InitPeers(self->libnetB);
    return 1;
}

/* 0x003043b0 (8 B) libnet shut down */
int PSXNetwork_Close(PSXNetwork *self)
{
    return Libnet_Exit();
}

/* 0x003043c0 (144 B) libnet's RPC buffer (made once, for an appId). NULL
   without one */
u8 *PSXNetwork_RpcBuffer(PSXNetwork *self, s32 appId)
{
    if (appId == 0)
        return NULL;
    if (self->rpcBuffer != NULL)
        return self->rpcBuffer;
    if (!PSXNetwork_HaveRpcBuffer()) {
        self->rpcBuffer = (u8 *)Mem_New(0x80, kFile, 1078);
        Libnet_SetRpcBuffers(self->rpcBuffer, self->rpcBuffer + 0x40);
        PSXNetwork_InitRpcBuffer(self, appId);
    }
    return self->rpcBuffer;
}

/* 0x00304450 (8 B) */
int PSXNetwork_HaveRpcBuffer(void)
{
    return 0;
}

/* 0x00304460 (8 B) */
int PSXNetwork_InitRpcBuffer(PSXNetwork *self, s32 appId)
{
    return 0;
}

/* 0x00304470 (324 B) vtable slot 12: the status text cleared; up - the
   link watched (a lost link or a failed PPPoE session an error); closing,
   connecting followed. The children's */
int PSXNetwork_Tick(PSXNetwork *self, float dt)
{
    s32 device;

    self->statusText[0] = 0;
    switch (self->state) {
    case PSXNET_STATE_CONNECTING:
        PSXNetwork_TickConnecting(self, dt, self->statusText);
        break;
    case PSXNET_STATE_CLOSING:
        PSXNetwork_TickClosing(self);
        break;
    case PSXNET_STATE_UP:
        if (EzNetCtl_GetStatus(self->status) != 0)
            break;
        device = self->device;
        if (device == PSXNET_DEVICE_USB || device == PSXNET_DEVICE_SMAP) {
            switch (self->status->link) {
            case 0:
                self->error = 1;
                break;
            case 1:
                self->error = 0;
                break;
            }
            if (PSXNetwork_UsesPppoe(self)) {
                switch (self->status->state) {
                case PSXNET_LINK_FAILED:
                    self->error = 1;
                    break;
                }
            }
        } else if (device == 1 || device == PSXNET_DEVICE_MODEM) {
            if (self->status->state != PSXNET_LINK_FAILED)
                self->error = 0;
            else
                self->error = 1;
        }
        break;
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x003045c0 (108 B) up over ethernet with PPPoE */
int PSXNetwork_UsesPppoe(PSXNetwork *self)
{
    u8 p;

    if (self->state != PSXNET_STATE_UP)
        return 0;
    if (self->device == PSXNET_DEVICE_USB || self->device == PSXNET_DEVICE_SMAP) {
        p = self->configs[self->selected].pppoe;
        return p != 0 && ((p & 0xff) ^ 0xff) != 0;
    }
    return 0;
}

/* 0x00304630 (44 B) libnet asked about handle (the answers dropped) */
void PSXNetwork_PeerAddress(PSXNetwork *self, s32 handle)
{
    s32 a, b, c, d;

    Libnet_PeerInfo(handle, &a, &b, &c, &d);
}

/* 0x00304660 (164 B) vtable slot 27: host's address (16 B) into addr (5 s,
   two tries). 1 */
int PSXNetwork_Resolve(PSXNetwork *self, const char *host, void *addr)
{
    u8 tmp[0x10];

    sceSifMInitRpc(0);
    Dns_Open(s_dns, 0x800, 0x2000, 0x20);
    Dns_Lookup(s_dns, s_dnsRequest, 0, tmp, host, 5000, 2);
    Dns_Read(s_dns, s_dnsRequest, addr, 0x10, tmp);
    Dns_Close(s_dns);
    return 1;
}

/* 0x00304710 (196 B) the oldest queued packet into dst (the receive
   thread held off). n, or 0 with fewer queued */
s32 Net_PopPacket(void *dst, s32 n)
{
    s32 got;

    got = 0;
    ChangeThreadPriority(s_mainThread, 0x62);
    if (s_packetCount >= n) {
        memcpy(dst, s_packets[s_readIndex], NET_PACKET_SIZE);
        s_packetCount--;
        s_readIndex = (s_readIndex + 1) & (NET_PACKET_SLOTS - 1);
        got = n;
    }
    ChangeThreadPriority(s_mainThread, 100);
    return got;
}

/* 0x003047e0 (64 B) the receive thread held off (the main thread above
   it) or let run */
void Net_HoldPackets(s32 hold)
{
    if (!(hold == 0))
        ChangeThreadPriority(s_mainThread, 0x62);
    else
        ChangeThreadPriority(s_mainThread, 100);
}

/* 0x00304820 (32 B) the packet being received (the handler's) */
void Net_PeekPacket(void *dst)
{
    memcpy(dst, s_packets[s_writeIndex], NET_PACKET_SIZE);
}

/* 0x00304840 (192 B) the receive thread: whole packets (size + 8 B) read;
   each to the handler, else queued */
static void Net_RecvThread(void *arg)
{
    s32 header[2];
    s32 n;

    for (;;) {
        do {
            n = NetRpc_Recv(s_recvSocket, s_packets[s_writeIndex], NET_PACKET_SIZE, 0);
            memcpy(header, s_packets[s_writeIndex], 8);
        } while (n != header[0] + 8);
        if (g_netPacketHandler != NULL) {
            g_netPacketHandler();
            continue;
        }
        s_packetCount++;
        s_writeIndex = (s_writeIndex + 1) & (NET_PACKET_SLOTS - 1);
    }
}

/* 0x00304900 (620 B) the sockets (receive bound to port 0x1234, two more,
   the third connected to the broadcast address; five tries each) and the
   receive thread (priority 99) */
void Net_StartRecv(void)
{
    s32 r;
    s32 i;

    s_mainThread = GetThreadId();
    ChangeThreadPriority(s_mainThread, 100);
    s_recvSocket = NetRpc_Socket(0x3c, 2, 0);
    s_socketB = NetRpc_Socket(0x3c, 2, 0);
    g_netSendSocket = NetRpc_Socket(0x3c, 2, 0);
    s_bindAddr.len = 0x10;
    s_bindAddr.family = 0x3c;
    s_bindAddr.port = 0x3412;
    s_bindAddr.addr = 0;
    s_bindAddr.pad[0] = 0;
    s_addrB.len = 0x10;
    s_broadcastAddr.len = 0x10;
    s_addrB.family = 0x3c;
    s_broadcastAddr.family = 0x3c;
    s_addrB.port = 0x3412;
    s_broadcastAddr.port = 0x3412;
    s_broadcastAddr.addr = 0xffffffff;
    s_broadcastAddr.pad[0] = 0xffffffff;
    for (r = -1, i = 0; i < 5 && r != 0; i++)
        r = NetRpc_BindSocket(s_recvSocket, &s_bindAddr, 0x10);
    s_bindAddr.port = 0;
    for (r = -1, i = 0; i < 5 && r != 0; i++)
        r = NetRpc_BindSocket(s_socketB, &s_bindAddr, 0x10);
    for (r = -1, i = 0; i < 5 && r != 0; i++)
        r = NetRpc_BindSocket(g_netSendSocket, &s_bindAddr, 0x10);
    for (r = -1, i = 0; i < 5 && r != 0; i++)
        r = NetRpc_Connect(g_netSendSocket, &s_broadcastAddr, 0x10);
    s_recvThreadParam.entry = Net_RecvThread;
    s_recvThreadParam.stack = s_recvStack;
    s_recvThreadParam.stackSize = sizeof(s_recvStack);
    s_recvThreadParam.initPriority = 99;
    s_recvThreadParam.gpReg = _gp;
    s_recvThread = CreateThread(&s_recvThreadParam);
    if (s_recvThread >= 0)
        StartThread(s_recvThread, NULL);
}

/* 0x00304b70 (88 B) the thread and the sockets gone */
void Net_StopRecv(void)
{
    TerminateThread(s_recvThread);
    DeleteThread(s_recvThread);
    NetRpc_Exit();
    NetRpc_Close(s_recvSocket);
    NetRpc_Close(s_socketB);
    NetRpc_Close(g_netSendSocket);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043d1e0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043d1f8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043d208 */
static const void *PSXNetwork_typeinfo_bases[] = {           /* 0x0043d210 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *PSXNetwork_typeinfo[2] = { "PSXNetwork", PSXNetwork_typeinfo_bases };          /* 0x0043d228 */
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
void *PSXNetwork_vtable[] = {                 /* 0x0045f910 */
    (void *)PSXNetwork_typeinfo, 0, (void *)PSXNetwork_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PSXNetwork_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PSXNetwork_Resolve,
};
