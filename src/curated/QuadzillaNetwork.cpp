/* QuadzillaNetwork.cpp - curated reconstruction of TU "QuadzillaNetwork.cpp"
 * (0x304bd0-0x30983f, its name at 0x43d230): QuadzillaNetwork (curated/
 * quadzilla_network.h), the game's PSXNetwork - the racers shared: this
 * console's quad state (NetQuadState) sent each frame (i.LINK packets, or
 * the DME object "VechicleInfo" online), the last five states of each
 * peer kept (an i.LINK packet's handler fills them), the event's
 * handshake flags, the remote quads moved from the states, the i.LINK
 * link watched (15 s without a packet).
 * PSXNetwork.cpp ends before it; QuadzillaNetworkCallbacks.cpp follows.
 *
 * Then the remote quads moved (ReadQuad), the online pump thread, the UI's
 * messages sent, the DME objects' and the connections' callbacks.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_network.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_rider.h"    /* QuadzillaRider */
#include "curated/wrecker.h"            /* Wrecker */
#include "curated/quadzilla_overlay_manager.h" /* the menus, the info text */
#include "curated/quadzilla_overlays.h" /* QuadzillaInfoText_Show */
#include "curated/psx_render.h"         /* Mem_*, memcpy */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004aeb30 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004aeb40 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004aeb50 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004aeb60 (not used) */

extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */
extern int   Orientation_FromVectors(const Vec4 *fwd, const Vec4 *up, float *yaw, float *pitch,
                                     float *roll, float *sinRoll, float *cosRoll,
                                     float *cosPitch, float *sinPitch);         /* 0x00140d90 */
extern int   NetRpc_StatusFlags(void);                                          /* 0x001cc220 */
extern int   NetRpc_PollStatus(void);                                           /* 0x001cc190 */
extern int   NetRpc_Send(s32 s, const void *data, s32 len, s32 flags);          /* 0x001cc490 */
extern int   NetRpc_SendAsync(s32 s, const void *data, s32 len, s32 flags);     /* 0x001cc590 */
/* the connections' (QuadzillaUINetworkManager.cpp's TU, not yet curated) */
extern GameObject *g_lanConnection;             /* 0x004b7e78 */
extern int   LanNetworkConnection_EndGame(GameObject *self);                    /* 0x00318e50 */
extern int   MediusConnection_LeaveGame(GameObject *self);                      /* 0x00316ce0 */
/* the SDK's network library (names ours, from their use) */
extern int   Net_PublishObject(s32 object);                                     /* 0x00395748 */
extern int   Net_GetObject(void **out, s32 object);                             /* 0x00397270 */
extern int   Net_GetPlayerIndex(s32 *out, s32 handle);                          /* 0x00397438 */
extern void  Net_SetBufferSizes(s32 send, s32 recv);                            /* 0x00399868 */
extern void  Net_LeaveSession(void);                                            /* 0x003999e8 */
extern int   Net_CreateObject(s32 *out, s32 a1, s32 a2, s32 a3, s32 a4, s32 size, s32 a6,
                              s32 a7, const char *name, s32 a9);                                          /* 0x0039c288 */
extern int   NetLib_0039e778(void);                                             /* 0x0039e778 */
extern void  Net_Update(s32 *a);                                                /* 0x0039e9d0 */
extern void  Dme_BeginFields(void);                                             /* 0x003a54e0 */
extern int   Dme_AddField(s32 *handle, s32 offset, s32 size, s32 type, s32 count,
                          const NetSyncDesc *desc);                             /* 0x003a5508 */
extern int   Dme_CreateObject(s32 *out, const char *name, s32 size);            /* 0x003a56f8 */
extern int   Dme_SetCallbacks(s32 object, void *a, void *b, void *c);           /* 0x003a5a98 */
extern void  NetLib_003969a0(s32 *out, s32 addr);                               /* 0x003969a0 */
extern void  NetLib_00398470(s32 kind, s32 to, s32 a1, u32 session, s32 size,
                             const void *data);                                 /* 0x00398470 a
                                                                                   message sent */
extern int   Net_SetPlayerActive(s32 handle, s32 on);                           /* 0x0039b2e8 */
extern void  MediusLib_003acd50(void);                                          /* 0x003acd50 */
extern void  MediusLib_003b0470(void);                                          /* 0x003b0470 */
extern s32   g_netSession;                      /* 0x00408b70 (-1; the network TU's) */
extern u8    g_netMessage[0x2c];                /* 0x004b7e30 the UI's message (a magic, then
                                                   QuadzillaUIPages' g_netUIPacket) */
extern void  Orientation_ToVectors(Vec4 *fwd, Vec4 *up, float yaw, float pitch, float roll); /* 0x00141150 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
/* the kernel's */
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

typedef struct SemaParam {
    int         count;              /* +0x00 */
    int         maxCount;           /* +0x04 */
    int         initCount;          /* +0x08 */
    int         waitThreads;        /* +0x0c */
    u32         attr;               /* +0x10 */
    u32         option;             /* +0x14 */
} SemaParam;

extern int   CreateThread(ThreadParam *param);                                  /* 0x00359fa0 */
extern int   StartThread(int tid, void *arg);                                   /* 0x00359fc0 */
extern int   ChangeThreadPriority(int tid, int priority);                       /* 0x0035a030 */
extern int   GetThreadId(void);                                                 /* 0x0035a090 */
extern int   CreateSema(SemaParam *param);                                      /* 0x0035a1a0 */
extern int   SignalSema(int sid);                                               /* 0x0035a1c0 */
extern int   WaitSema(int sid);                                                 /* 0x0035a1e0 */
extern int   PollSema(int sid);                                                 /* 0x0035a1f0 */
extern char  _gp[];
extern float sqrtf(float x);                                                    /* sqrt.s */

static const char kFile[] = "QuadzillaNetwork.cpp";

#define QUADZILLANETWORK_VTABLE (QuadzillaNetwork_vtable)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define EVENT()                 ((QuadzillaEvent *)GAME()->event)
#define OVERLAYS()              ((QuadzillaOverlayManager *)EVENT()->overlays)
#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define MENU_ACTIVE(m)          (((GameObject *)(m))->flags & GOFLAG_ACTIVE)
#define MENU_104(m)             (*(s32 *)((u8 *)(m) + 0x104))
#define REC_U32(r, off)         (*(u32 *)((u8 *)(r) + (off)))
#define REC_F32(r, off)         (*(float *)((u8 *)(r) + (off)))
#define QUAD_OF(self)           ((self)->vehicles[(self)->player])
#define ONLINE(self)            ((self)->base.mode == 1 || (self)->base.mode == 2)
#define WARN_MS                 15000   /* an i.LINK peer silent this long: lost */

/* the TU's data */
NetPeerState g_netPeers[4];                     /* 0x004aeb70 */
static NetQuadState *s_history[4][NET_HISTORY]; /* 0x004aebc0 the states received */
static s32   s_head[4];                         /* 0x004aec10 the newest */
static s32   s_count[4];                        /* 0x004aec20 not yet read (<= 2) */
s32          g_netStartSema;                    /* 0x004aec30 */
s32          g_netReadySema;                    /* 0x004aec38 */
s32          g_netDoneSema;                     /* 0x004aec40 */
static s32   s_fieldA;                          /* 0x004aec48 the DME fields' handles */
static s32   s_fieldB;                          /* 0x004aec50 */
static s32   s_fieldC;                          /* 0x004aec58 */
static s32   s_sendAsync;                       /* 0x004aec60 */
s32          g_netRecvStatus;                   /* 0x004aec80 the RPC status at the last read */
static u8    s_pumpStack[0x8000] __attribute__((aligned(16))); /* 0x004afca0 */
u8           g_netRecvPacket[0x110];            /* 0x004aec90 the packet read last (8 B of
                                                   header, a NetQuadState) */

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

static inline NetFilter *NetFilter_New(float rate, int line)
{
    NetFilter *f = (NetFilter *)Mem_New(sizeof(NetFilter), kFile, line);

    if (f != NULL) {
        f->value = 0.0f;
        f->rate = rate;
        f->max = 3.4028235e38f;
        f->min = -3.4028235e38f;
        f->gain = 1.0f;
    }
    return f;
}

/* 0x00304bd0 (948 B) an i.LINK packet's handler (the receive thread's):
   a peer's state not seen yet stored as its newest (moved on by 0.09 s
   of its velocity), its arrival time kept, the peer marked playing */
static void QuadzillaNetwork_OnPacket(void)
{
    NetQuadState *recv;
    NetQuadState *cur;
    NetQuadState *next;
    s32 player;

    g_netRecvStatus = NetRpc_StatusFlags();
    Net_PeekPacket(g_netRecvPacket);
    if (EVENT() != NULL && EVENT()->field_144 != 0)
        return;
    recv = (NetQuadState *)(g_netRecvPacket + 8);
    player = recv->player;
    if (player < 0 || player >= 4)
        return;
    if (player == SETTINGS()->local.id)
        return;
    cur = s_history[player][s_head[player]];
    if (cur == NULL)
        return;
    if (cur->time == recv->time)
        return;
    if (++s_head[player] >= 5)
        s_head[player] = 0;
    next = s_history[player][s_head[player]];
    if (next == NULL)
        return;
    memcpy(next, recv, sizeof(NetQuadState));
    next->posX = next->velX * 0.09f + next->posX;
    next->posY = next->velY * 0.09f + next->posY;
    next->posZ = next->velZ * 0.09f + next->posZ;
    ((float (*)[NET_HISTORY])((QuadzillaNetwork *)GAME()->network)->recvTime)[player][s_head[player]] =
        (float)Timer_Ms() / 1000.0f;
    s_count[player]++;
    if (s_count[player] >= 3)
        s_count[player]--;
    SETTINGS()->padUsed[player] = 1;
    SETTINGS()->local.used = 1;
    ((QuadzillaNetwork *)GAME()->network)->lastHeard = Timer_Ms();
}

/* 0x00304f90 (288 B) nothing allocated, no session */
QuadzillaNetwork *QuadzillaNetwork_ctor(QuadzillaNetwork *self, int active)
{
    s32 i;
    s32 k;
    Vec4 *p;

    PSXNetwork_ctor(&self->base, active);
    self->base.base.vptr = QUADZILLANETWORK_VTABLE;
    p = self->field_7af0;
    do {
        VU0_SET_DEFAULT(p);
        p++;
    } while (p < self->field_7af0 + 4);
    self->active = 0;
    self->vehicles = NULL;
    self->player = -1;
    self->localState = NULL;
    self->leaving = 0;
    self->leaveCount = -1;
    self->clearCount = 0;
    self->flags = 0;
    self->field_7be8 = 0;
    self->startTime = 0;
    self->stateTime = 0;
    self->menuByte = 0;
    self->lastHeard = -1;
    self->nextWarning = -1;
    self->menu = 0;
    self->lastSendTime = 0.0f;
    self->iLinkError = 0;
    for (i = 0; i < 4; i++) {
        self->filterZ[i] = NULL;
        self->filterY[i] = NULL;
        self->filterX[i] = NULL;
        self->filterSteer[i] = NULL;
        self->filterRiderB[i] = NULL;
        self->filterRiderA[i] = NULL;
        for (k = 0; k < NET_HISTORY; k++)
            s_history[i][k] = NULL;
        self->field_7bd8[i] = 0;
    }
    self->field_7f1c = -1;
    return self;
}

/* 0x003050b0 (452 B) the filters, the local state and the histories
   freed */
QuadzillaNetwork *QuadzillaNetwork_dtor(QuadzillaNetwork *self, short flag)
{
    s32 i;
    s32 k;

    if (self != NULL) {
        self->base.base.vptr = QUADZILLANETWORK_VTABLE;
        for (i = 0; i < 4; i++) {
            if (self->filterX[i] != NULL)
                Mem_Delete(self->filterX[i]);
            if (self->filterY[i] != NULL)
                Mem_Delete(self->filterY[i]);
            if (self->filterZ[i] != NULL)
                Mem_Delete(self->filterZ[i]);
            if (self->filterSteer[i] != NULL)
                Mem_Delete(self->filterSteer[i]);
            if (self->filterRiderB[i] != NULL)
                Mem_Delete(self->filterRiderB[i]);
            if (self->filterRiderA[i] != NULL)
                Mem_Delete(self->filterRiderA[i]);
        }
        if (self->localState != NULL)
            Mem_Free(self->localState, kFile, 164);
        for (i = 0; i < 4; i++) {
            for (k = 0; k < NET_HISTORY; k++) {
                if (s_history[i][k] != NULL)
                    Mem_Free(s_history[i][k], kFile, 169);
            }
            s_head[i] = 0;
        }
        PSXNetwork_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00305280 (16 B) vtable slot 10 */
GameObject *QuadzillaNetwork_Initialize(QuadzillaNetwork *self)
{
    self->field_7ee8 = 0x18;
    return GameObject_Self(&self->base.base);
}

/* 0x00305290 (940 B) mode's network started; each peer's filters and
   histories made (and cleared); i.LINK's local state, or the DME's sync
   started */
void QuadzillaNetwork_AllocPlayers(QuadzillaNetwork *self, s32 mode)
{
    s32 i;
    s32 k;

    PSXNetwork_Start(&self->base, mode);
    for (i = 0; i < 4; i++) {
        if (self->filterX[i] == NULL)
            self->filterX[i] = NetFilter_New(0.2f, 189);
        if (self->filterY[i] == NULL)
            self->filterY[i] = NetFilter_New(0.2f, 190);
        if (self->filterZ[i] == NULL)
            self->filterZ[i] = NetFilter_New(0.2f, 191);
        if (self->filterSteer[i] == NULL)
            self->filterSteer[i] = NetFilter_New(0.1f, 192);
        if (self->filterRiderB[i] == NULL)
            self->filterRiderB[i] = NetFilter_New(0.1f, 193);
        if (self->filterRiderA[i] == NULL)
            self->filterRiderA[i] = NetFilter_New(0.1f, 194);
        self->lag[i] = 0.0f;
        self->field_7c38[i] = 0.0f;
        self->field_7c48[i] = 0.0f;
        self->field_7c18[i] = 0.0f;
        self->field_7c28[i] = 0.0f;
        self->field_7c08[i] = 0.0f;
        s_head[i] = 0;
        s_count[i] = 0;
        self->field_7bd8[i] = 0;
        self->iLinkError = 0;
        for (k = 0; k < NET_HISTORY; k++) {
            if (s_history[i][k] == NULL)
                s_history[i][k] = (NetQuadState *)Mem_AllocTemp(sizeof(NetQuadState), kFile, 206);
            s_history[i][k]->time = 0.0f;
            s_history[i][k]->flags = 0;
            self->recvTime[i][k] = 0.0f;
        }
    }
    if (mode == 0) {
        if (self->localState == NULL)
            self->localState = (NetQuadState *)Mem_AllocTemp(sizeof(NetQuadState), kFile, 214);
    } else if (mode == 1 || mode == 2) {
        QuadzillaNetwork_SetupPump(self);
    }
}

/* 0x00305640 (456 B) AllocPlayers undone */
void QuadzillaNetwork_FreePlayers(QuadzillaNetwork *self)
{
    s32 i;
    s32 k;

    for (i = 0; i < 4; i++) {
        if (self->filterX[i] != NULL) {
            Mem_Delete(self->filterX[i]);
            self->filterX[i] = NULL;
        }
        if (self->filterY[i] != NULL) {
            Mem_Delete(self->filterY[i]);
            self->filterY[i] = NULL;
        }
        if (self->filterZ[i] != NULL) {
            Mem_Delete(self->filterZ[i]);
            self->filterZ[i] = NULL;
        }
        if (self->filterSteer[i] != NULL) {
            Mem_Delete(self->filterSteer[i]);
            self->filterSteer[i] = NULL;
        }
        if (self->filterRiderB[i] != NULL) {
            Mem_Delete(self->filterRiderB[i]);
            self->filterRiderB[i] = NULL;
        }
        if (self->filterRiderA[i] != NULL) {
            Mem_Delete(self->filterRiderA[i]);
            self->filterRiderA[i] = NULL;
        }
        self->lag[i] = 0.0f;
        self->field_7c38[i] = 0.0f;
        self->field_7c48[i] = 0.0f;
        self->field_7c18[i] = 0.0f;
        self->field_7c28[i] = 0.0f;
        self->field_7c08[i] = 0.0f;
        s_head[i] = 0;
        s_count[i] = 0;
        self->field_7bd8[i] = 0;
        self->iLinkError = 0;
        for (k = 0; k < NET_HISTORY; k++) {
            Mem_Free(s_history[i][k], kFile, 266);
            s_history[i][k] = NULL;
        }
    }
    if (self->base.mode == 0) {
        Mem_Free(self->localState, kFile, 272);
        self->localState = NULL;
    } else if (ONLINE(self)) {
        QuadzillaNetwork_StopPump(self);
    }
}

/* 0x00305810 (32 B) */
int QuadzillaNetwork_Connect(QuadzillaNetwork *self, s32 config)
{
    return PSXNetwork_Connect(&self->base, config) != 0;
}

/* 0x00305830 (56 B) online: the library's buffers (64 KB each way) */
void QuadzillaNetwork_InitBuffers(QuadzillaNetwork *self)
{
    if (ONLINE(self))
        Net_SetBufferSizes(0x10000, 0x10000);
}

/* a field's offset and a group's span, taken on a local state (not folded:
   the original subtracts the addresses at run time), and the scalar fields'
   offsets from the state's address kept in a pointer */
#define ST_OFF(m)       ((s32)((u8 *)&st.m - (u8 *)&st))
#define ST_SPAN(a, b)   ((s32)((u8 *)&st.b - (u8 *)&st.a))
#define ST_OFFB(m)      ((s32)((u8 *)&st.m - base))

/* 0x00305870 (964 B) online: the state's DME object "VechicleInfo" laid
   out (three groups at 20, 100 and 100 Hz: the motion, the wheels and
   rider, the bytes; then each word) with its callbacks. Whether made
   (i.LINK: 1) */
int QuadzillaNetwork_RegisterSync(QuadzillaNetwork *self)
{
    NetQuadState st;
    s32 ok = 1;
    s32 k0, k1, k2;
    u8 *base;

    if (ONLINE(self)) {
        k0 = (s32)((self->base.link == 3) ? 66.667f : 66.667f);
        k1 = (s32)((self->base.link == 3) ? 133.333f : 133.333f);
        k2 = (s32)((self->base.link == 3) ? 266.667f : 266.667f);
        self->syncs[0].kind = k0;
        self->syncs[0].priority = 1;
        self->syncs[0].period = 0.05000000074505806;
        self->syncs[0].size = 0x10;
        self->syncs[1].kind = k1;
        self->syncs[1].priority = 1;
        self->syncs[1].period = 0.009999999776482582;
        self->syncs[1].size = 0x10;
        self->syncs[2].kind = k2;
        self->syncs[2].priority = 2;
        self->syncs[2].period = 0.009999999776482582;
        self->syncs[2].size = 0x10;
        Dme_BeginFields();
        Dme_AddField(&s_fieldA, ST_OFF(time), 1, 1, ST_SPAN(time, tireSpin), &self->syncs[0]);
        Dme_AddField(&s_fieldB, ST_OFF(tireSpin), 1, 1, ST_SPAN(tireSpin, riderState), &self->syncs[1]);
        Dme_AddField(&s_fieldC, ST_OFF(riderState), 1, 1, ST_SPAN(riderState, rider400), &self->syncs[2]);
        base = (u8 *)&st;
        Dme_AddField(&self->fieldFloats[0], ST_OFFB(rider400), 4, 6, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldFloats[1], ST_OFFB(crouch), 4, 6, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldFloats[2], ST_OFFB(engineDir), 4, 6, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldFloats[3], ST_OFFB(raceTime), 4, 6, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldFloats[4], ST_OFFB(bestLap), 4, 6, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldFloats[5], ST_OFFB(points), 4, 6, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldFloats[6], ST_OFFB(speed), 4, 6, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldFloats[7], ST_OFFB(stateTime), 4, 6, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldPlayer, ST_OFFB(player), 4, 2, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldFlags, ST_OFFB(recFlags), 4, 2, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldIndex, ST_OFFB(index), 2, 2, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldMenu, ST_OFFB(menu), 1, 1, 1, &self->syncs[2]);
        Dme_AddField(&self->fieldThrottle, ST_OFFB(throttle), 1, 0, 1, &self->syncs[2]);
        if (Dme_CreateObject(&self->dmeObject, "VechicleInfo", sizeof(NetQuadState)) != 0)
            ok = 0;
        if (Dme_SetCallbacks(self->dmeObject, (void *)QuadzillaNetwork_OnDmeCreate,
                             (void *)QuadzillaNetwork_OnDmeUpdate,
                             (void *)QuadzillaNetwork_OnDmeDestroy) != 0)
            ok = 0;
    }
    return ok;
}

/* 0x00305c40 (60 B) the session over: no vehicles, the heads cleared. 1 */
int QuadzillaNetwork_Close(QuadzillaNetwork *self)
{
    s_head[0] = 0;
    s_head[1] = 0;
    s_head[2] = 0;
    s_head[3] = 0;
    self->active = 0;
    self->vehicles = NULL;
    self->lastHeard = -1;
    self->nextWarning = -1;
    return 1;
}

/* 0x00305c80 (324 B) this console's racer set; the peers and every
   session value cleared */
void QuadzillaNetwork_SetPlayer(QuadzillaNetwork *self, s32 player)
{
    s32 i;

    self->player = player;
    for (i = 0; i < 4; i++) {
        s_head[i] = 0;
        s_count[i] = 0;
        self->lag[i] = 0.0f;
        self->field_7c38[i] = 0.0f;
        self->field_7c48[i] = 0.0f;
        self->field_7c18[i] = 0.0f;
        self->field_7c28[i] = 0.0f;
        self->field_7bd8[i] = 0;
        self->field_7c08[i] = 0.0f;
    }
    for (i = 0; i < 4; i++) {
        g_netPeers[i].id = -1;
        g_netPeers[i].object = -1;
        g_netPeers[i].state = NULL;
        g_netPeers[i].field_c = 0;
        g_netPeers[i].field_10 = 0;
    }
    self->active = 0;
    self->vehicles = NULL;
    self->leaving = 0;
    self->leaveCount = -1;
    self->clearCount = 0;
    self->flags = 0;
    self->field_7be8 = 0;
    self->startTime = 0;
    self->stateTime = 0;
    self->menuByte = 0;
    self->lastHeard = -1;
    self->nextWarning = -1;
    self->menu = 0;
    self->lastSendTime = 0.0f;
    self->iLinkError = 0;
}

/* 0x00305dd0 (260 B) the racers set and this console's state made (its
   handle: online the local peer's, or the start's host; i.LINK the local
   racer); the session on */
int QuadzillaNetwork_SetVehicles(QuadzillaNetwork *self, struct QuadzillaVehicle **vehicles)
{
    s32 id;                                     /* not set for i.LINK (as the original;
                                                   the owner flag is not used) */

    if (ONLINE(self)) {
        if (GAME()->field_2b4 != 0) {
            Net_GetPlayerIndex(&id, g_netHandleA);
        } else {
            Net_GetPlayerIndex(&id, SETTINGS()->local.addrA);
            g_netHandle = SETTINGS()->local.addrB;
        }
    } else if (self->base.mode == 0) {
        g_netHandle = SETTINGS()->local.id;
        g_netHandleA = SETTINGS()->local.id;
    }
    self->vehicles = vehicles;
    if (g_netHandle == id)
        QuadzillaNetwork_CreateLocalState(self, g_netHandle, 1);
    else
        QuadzillaNetwork_CreateLocalState(self, g_netHandle, 0);
    self->leaving = 0;
    self->active = 1;
    return 1;
}

/* 0x00305ee0 (32 B) */
int QuadzillaNetwork_CreateLocalState(QuadzillaNetwork *self, s32 handle, s32 owner)
{
    return QuadzillaNetwork_CreateState(self, handle) != 0;
}

/* 0x00305f00 (1752 B) handle's peer this console's: its state (online a
   new DME object's, else the local one) filled from the quad; the packet
   handler set. 0 when it has one already (or online no object) */
int QuadzillaNetwork_CreateState(QuadzillaNetwork *self, s32 handle)
{
    NetQuadState *st;
    QuadzillaRider *rider;
    s32 dme;
    void *object;
    float yaw, pitch, roll, sr, cr, cp, sp;

    self->field_7af0[0] = s_origin;
    self->field_7af0[1] = s_origin;
    self->field_7af0[2] = s_origin;
    self->field_7af0[3] = s_origin;
    if (ONLINE(self)) {
        self->base.result = Net_CreateObject(&dme, 1, 2, 0, 0,
                                             (self->base.link != 3) ? 4000 : 4000, 0, 0,
                                             "VehicleObject", self->dmeObject);
        Net_GetObject(&object, dme);
        if (object == NULL)
            return 0;
    } else if (self->base.mode == 0) {
        dme = 0;
    }
    self->index = (u16)handle;
    g_netPeers[handle].id = handle;
    g_netPeers[handle].object = dme;
    g_netPeers[handle].field_10 = 1;
    g_netPeers[handle].field_c = 1;
    if (g_netPeers[handle].state == NULL) {
        if (ONLINE(self))
            st = *(NetQuadState **)((u8 *)object + 0x1c);
        else if (self->base.mode == 0)
            st = self->localState;
        g_netPeers[handle].state = st;
        st->time = (float)Timer_Ms() / 1000.0f;
        st->posX = QUAD_OF(self)->pos.x;
        st->posY = QUAD_OF(self)->pos.y;
        st->posZ = QUAD_OF(self)->pos.z;
        st->velX = QUAD_OF(self)->base.base.body->velocity.x;
        st->velY = QUAD_OF(self)->base.base.body->velocity.y;
        st->velZ = QUAD_OF(self)->base.base.body->velocity.z;
        Orientation_FromVectors(&QUAD_OF(self)->dir, &QUAD_OF(self)->up, &yaw, &pitch, &roll, &sr, &cr, &cp, &sp);
        st->yaw = yaw;
        st->pitch = pitch;
        st->roll = roll;
        st->tireSpin = QUAD_OF(self)->base.base.tires[0]->spin;
        st->spinY = QUAD_OF(self)->base.base.body->spin.y;
        st->steerAngle = QUAD_OF(self)->base.base.steerAngle;
        st->riderA = *(float *)((u8 *)((QuadzillaRider *)QUAD_OF(self)->rider) + 0x3c4);
        st->riderB = *(float *)((u8 *)((QuadzillaRider *)QUAD_OF(self)->rider) + 0x3c8);
        st->riderState = *(s8 *)((u8 *)((QuadzillaRider *)QUAD_OF(self)->rider) + 0x408);
        st->rider4e4 = *(s8 *)((u8 *)((QuadzillaRider *)QUAD_OF(self)->rider) + 0x4e4);
        st->wreckSet = (u8)(u32)((Wrecker *)*(void **)((u8 *)((QuadzillaRider *)QUAD_OF(self)->rider) + 0x24c))->motionSet;
        st->wreckMotion = *(s8 *)&((Wrecker *)*(void **)((u8 *)((QuadzillaRider *)QUAD_OF(self)->rider) + 0x24c))->motion;
        st->wreckState = *(s8 *)&QUAD_OF(self)->wreckState;
        st->index = self->index;
        st->flags = 0;
        st->throttle = (u8)(u32)QUAD_OF(self)->base.base.engine->throttle;
        st->rider400 = *(float *)((u8 *)((QuadzillaRider *)QUAD_OF(self)->rider) + 0x400);
        st->crouch = *(float *)((u8 *)((QuadzillaRider *)QUAD_OF(self)->rider) + 0x3cc);
        st->engineDir = QUAD_OF(self)->base.base.engine->field_4c;
        st->raceTime = REC_F32(QUAD_OF(self)->base.base.driver, 0xe4);
        st->bestLap = REC_F32(QUAD_OF(self)->base.base.driver, 0x4c);
        st->points = REC_F32(QUAD_OF(self)->base.base.driver, 0x104);
        st->speed = QUAD_OF(self)->speed;
        st->stateTime = (float)self->stateTime;
        st->player = self->player;
        st->recFlags = REC_U32(QUAD_OF(self)->base.base.driver, 8);
    } else {
        return 0;
    }
    g_netPacketHandler = QuadzillaNetwork_OnPacket;
    if (ONLINE(self))
        Net_PublishObject(dme);
    return 1;
}

/* 0x003065e0 (48 B) online: the library pumped */
void QuadzillaNetwork_Poll(QuadzillaNetwork *self)
{
    Network_Update(0);
    Net_Update(&self->field_7ee8);
}

/* 0x00306610 (1476 B) vtable slot 12: the base's; online - pumped while
   up, the flags sent cleared after their frames, a pending leave done;
   i.LINK - the peer watched (15 s silent: lost, "Check i.LINK
   Connection." in a race), a leave done, the state sent. A client reads
   the host's menu byte. 1 */
#pragma opt_lifetimes off
int QuadzillaNetwork_Tick(QuadzillaNetwork *self, float dt)
{
    NetQuadState *st;
    GameObject *m;
    u32 flags;
    s32 peer;

    PSXNetwork_Tick(&self->base, dt);
    if (ONLINE(self)) {
        if (!(self->base.state != PSXNET_STATE_UP))
            QuadzillaNetwork_Poll(self);
        if (!(self->clearCount == 0) && --self->clearCount < 1) {
            st = g_netPeers[g_netHandle].state;
            if (st == NULL)
                return 1;
            st->flags = 0;
            self->clearCount = 0;
        }
        if (self->leaving != 0 && --self->leaveCount != 0) {
            Net_LeaveSession();
            if (self->base.mode == 2 && g_lanConnection != NULL)
                LanNetworkConnection_EndGame(g_lanConnection);
            if (self->base.mode == 1)
                MediusConnection_LeaveGame(g_mediusConnection);
            self->leaving = 0;
            self->active = 0;
        }
    } else if (self->base.mode == 0) {
        if (!(self->active == 0 || EVENT() == NULL))
        {
            peer = (SETTINGS()->local.id == 0) ? 1 : 0;
            if (!MENU_ACTIVE(((GameObject *)OVERLAYS()->pauseMenu)) && MENU_104(((GameObject *)OVERLAYS()->pauseMenu)) == 0 &&
                QuadzillaNetwork_PeerFlag((QuadzillaNetwork *)GAME()->network, peer, NETF_MENU, 0) == 0) {
                if (self->lastHeard == -1)
                    self->lastHeard = Timer_Ms();
                flags = (u32)RS_S32(EVENT()->iface.status, RS_FLAGS);
                if (!(!(flags & 1) || (flags & 2)))
        {
                    s64 now = Timer_Ms();

                    if (self->lastHeard + WARN_MS < now) {
                        if (self->nextWarning < now) {
                            QuadzillaOverlayManager *ov = OVERLAYS();

                            self->nextWarning = now + WARN_MS;
                            if ((!MENU_ACTIVE(ov->summary) ||
                                 MENU_104(ov->summary) != 0) &&
                                (!MENU_ACTIVE(ov->quitPrompt) ||
                                 MENU_104(ov->quitPrompt) != 0) &&
                                (!MENU_ACTIVE(ov->continueMenu) ||
                                 MENU_104(ov->continueMenu) != 0) &&
                                *(void **)((u8 *)*(void **)((u8 *)*(void **)(*(u8 **)&g_gameConfig + 0x29c) + 0xc0) + 0x4c) != NULL)
                                QuadzillaInfoText_Show((GameObject *)*(void **)((u8 *)*(void **)((u8 *)*(void **)(*(u8 **)&g_gameConfig + 0x29c) + 0xc0) + 0x4c), 5.0f, "Check i.LINK Connection.", 0, 0, -1.0f, -1);
                        }
                        self->iLinkError = 1;
                    } else {
                        self->iLinkError = 0;
                    }
                }
    else
        {
                    s64 now = Timer_Ms();

                    if (!((float)self->lastHeard < 0.0f ||
                        now <= self->lastHeard + WARN_MS))
        {
                        if (self->nextWarning < now)
                            SETTINGS()->padUsed[peer] = 0;
                        self->iLinkError = 1;
                    }
    else
        {
                        self->iLinkError = 0;
                    }
                }
            }
        }
    else
        {
            self->lastHeard = -1;
        }
        if (self->leaving != 0) {
            g_netPacketHandler = NULL;
            self->leaving = 0;
            self->active = 0;
        }
        QuadzillaNetwork_Send(self, 1, 0);
    }
    if (self->active != 0 && self->player != 0 &&
        (st = QuadzillaNetwork_Latest(self, 0)) != NULL)
        self->menuByte = st->menu;
    return 1;
}
#pragma opt_lifetimes reset

/* 0x00306be0 (16 B) */
s32 QuadzillaNetwork_PeerValue(QuadzillaNetwork *self, s32 i)
{
    return self->field_7eec[i];
}

/* 0x00306bf0 (72 B) every peer's history reset */
void QuadzillaNetwork_EventBegun(QuadzillaNetwork *self)
{
    s32 i;

    for (i = 0; i < 4; i++)
        QuadzillaNetwork_ResetPlayer(self, i);
}

/* 0x00306c40 (120 B) player's history emptied (times -1, flags 0); no
   menu */
void QuadzillaNetwork_ResetPlayer(QuadzillaNetwork *self, s32 player)
{
    NetQuadState *st;
    s32 k;

    s_head[player] = 0;
    s_count[player] = 0;
    for (k = 0; k < NET_HISTORY; k++) {
        st = s_history[player][k];
        if (st != NULL) {
            st->time = -1.0f;
            s_history[player][k]->flags = 0;
        }
    }
    self->menu = 0;
}

/* 0x00306cc0 (220 B) player's three states to interpolate (a the newest
   not yet read, b and c the two before); one read. Whether one was new */
int QuadzillaNetwork_History(QuadzillaNetwork *self, s32 player, NetQuadState **a,
                             NetQuadState **b, NetQuadState **c)
{
    s32 ret;
    s32 i;
    s32 left;
    s32 k;

    ret = 1;
    if (s_count[player] == 0) {
        ret = 0;
        left = 0;
    } else {
        s_count[player]--;
        left = s_count[player];
    }
    k = s_head[player];
    for (i = 0; i < left; i++) {
        k--;
        if (k < 0)
            k += 5;
    }
    *a = s_history[player][k];
    k--;
    if (k < 0)
        k += 5;
    *b = s_history[player][k];
    k--;
    if (k < 0)
        k += 5;
    *c = s_history[player][k];
    return ret;
}

/* 0x00306da0 (56 B) player's newest state */
NetQuadState *QuadzillaNetwork_Latest(QuadzillaNetwork *self, s32 player)
{
    return s_history[player][s_head[player]];
}

/* 0x00306de0 (164 B) every other playing peer has flag in its history */
int QuadzillaNetwork_AllFlag(QuadzillaNetwork *self, u32 flag)
{
    s32 i;
    s32 k;
    s32 found;

    for (i = 0; i < 4; i++) {
        if (i == self->player || !SETTINGS()->padUsed[i])
            continue;
        for (k = 0, found = 0; k < NET_HISTORY; k++) {
            if (flag & s_history[i][k]->flags) {
                found = 1;
                break;
            }
        }
        if (!found)
            return 0;
    }
    return 1;
}

/* 0x00306e90 (140 B) some other playing peer has flag in its history */
int QuadzillaNetwork_HostFlag(QuadzillaNetwork *self, u32 flag)
{
    s32 i;
    s32 k;

    for (i = 0; i < 4; i++) {
        if (i == self->player || !SETTINGS()->padUsed[i])
            continue;
        for (k = 0; k < NET_HISTORY; k++) {
            if (flag & s_history[i][k]->flags)
                return 1;
        }
    }
    return 0;
}

/* 0x00306f20 (8 B) the flags sent */
void QuadzillaNetwork_SetSync(QuadzillaNetwork *self, s32 flags)
{
    self->flags = (u16)flags;
}

/* 0x00306f30 (104 B) the first pad plays and so does another peer */
int QuadzillaNetwork_CanStart(QuadzillaNetwork *self)
{
    s32 i;
    s32 n = 0;

    if (!SETTINGS()->padUsed[0])
        return 0;
    for (i = 0; i < 4; i++) {
        if (i != self->player && SETTINGS()->padUsed[i])
            n++;
    }
    if (!(n == 0))
        return 1;
    return 0;
}

/* 0x00306fa0 (240 B) player (not this console) has flag in its history;
   clear: the host's flags taken over (and sent) - but a menu's only with
   a pad menu up */
int QuadzillaNetwork_PeerFlag(QuadzillaNetwork *self, s32 player, u32 flag, s32 clear)
{
    GameObject *m;
    s32 k;

    if (player == self->player)
        return 0;
    for (k = 0; k < NET_HISTORY; k++) {
        if (!(flag & s_history[player][k]->flags))
            continue;
        if (player == 0 && clear != 0 &&
            ((flag != NETF_MENU && self->menu == 0) ||
             ((m = (GameObject *)OVERLAYS()->padMenu) != NULL && MENU_ACTIVE(m)))) {
            self->flags |= s_history[player][k]->flags;
            QuadzillaNetwork_SendQuad(self, NULL, 0.0f);
        }
        return 1;
    }
    return 0;
}

/* 0x00307090 (136 B) state's flags sent (replace: only them); time kept
   (-1 none) */
void QuadzillaNetwork_SendState(QuadzillaNetwork *self, s32 state, s32 replace, s32 time)
{
    if (!(replace == 0))
        self->flags = state;
    else
        self->flags = self->flags | state;
    if (time == -1)
        self->stateTime = 0;
    else if (time != 0)
        self->stateTime = time;
    QuadzillaNetwork_SendQuad(self, NULL, 0.0f);
    if (ONLINE(self))
        NetLib_0039e778();
}

/* 0x00307120 (28 B) state's flags cleared (and sent) */
void QuadzillaNetwork_ClearState(QuadzillaNetwork *self, s32 state)
{
    self->flags &= ~state;
    QuadzillaNetwork_SendQuad(self, NULL, 0.0f);
}

/* 0x00307140 (96 B) quad's results taken from its peer's newest state;
   the event's points earned cleared */
void QuadzillaNetwork_CopyResults(QuadzillaNetwork *self, struct QuadzillaVehicle *quad)
{
    NetQuadState *st = QuadzillaNetwork_Latest(self, *(s32 *)quad->base.base.driver);

    REC_F32(quad->base.base.driver, 0xe4) = st->raceTime;
    REC_F32(quad->base.base.driver, 0x4c) = st->bestLap;
    REC_F32(quad->base.base.driver, 0x104) = st->points;
    EVENT()->earned = 0;
}

/* 0x003071a0 (20 B) the session left in the coming frames */
void QuadzillaNetwork_Leave(QuadzillaNetwork *self)
{
    self->leaving = 1;
    self->leaveCount = 50;
}

/* 0x003071c0 (1248 B) this console's state updated (the time past the
   last one sent; with quad, its motion, wheels, rider and results - a
   modem's without the wheel, the engine and the crouch) and sent */
s32 QuadzillaNetwork_SendQuad(QuadzillaNetwork *self, struct QuadzillaVehicle *quad, float dt)
{
    NetQuadState *st;
    QuadzillaRider *rider;
    float yaw, pitch, roll, sr, cr, cp, sp;
    float f;
    s32 r;

    if (EVENT() != NULL && EVENT()->field_144 != 0)
        return;
    if (self->active != 0) {
        if ((st = g_netPeers[g_netHandle].state) == NULL)
            return 0;
        st->flags = self->flags;
        st->time = (float)Timer_Ms() / 1000.0f;
        if (st->time <= self->lastSendTime)
            st->time = self->lastSendTime + dt + 1e-06f;
        self->lastSendTime = st->time;
        if (quad != NULL) {
            st->posX = quad->pos.x;
            st->posY = quad->pos.y;
            st->posZ = quad->pos.z;
            st->velX = quad->base.base.body->velocity.x;
            st->velY = quad->base.base.body->velocity.y;
            st->velZ = quad->base.base.body->velocity.z;
            Orientation_FromVectors(&quad->dir, &quad->up, &yaw, &pitch, &roll, &sr, &cr, &cp, &sp);
            if (yaw > 3.1415927f)
                yaw -= 6.2831855f;
            if (pitch > 3.1415927f)
                pitch -= 6.2831855f;
            if (roll > 3.1415927f)
                roll -= 6.2831855f;
            st->yaw = yaw;
            st->pitch = pitch;
            st->roll = roll;
            st->spinY = quad->base.base.body->spin.y;
            st->steerAngle = quad->base.base.steerAngle;
            if (self->base.link != PSXNET_DEVICE_MODEM)
                st->tireSpin = quad->base.base.tires[2]->spin;
            r = *(s32 *)((u8 *)((QuadzillaRider *)quad->rider) + 0x408);
            if (r != 6)
                st->riderState = (u8)r;
            st->rider4e4 = *(s8 *)((u8 *)((QuadzillaRider *)quad->rider) + 0x4e4);
            if (self->base.link != PSXNET_DEVICE_MODEM) {
                st->engineDir = quad->base.base.engine->field_4c;
                st->throttle = (u8)(s32)quad->base.base.engine->throttle;
                st->crouch = *(float *)((u8 *)((QuadzillaRider *)quad->rider) + 0x3cc);
            }
            st->riderA = *(float *)((u8 *)((QuadzillaRider *)quad->rider) + 0x3c4);
            st->riderB = *(float *)((u8 *)((QuadzillaRider *)quad->rider) + 0x3c8);
            st->wreckState = *(s8 *)&quad->wreckState;
            f = ((Wrecker *)*(void **)((u8 *)((QuadzillaRider *)quad->rider) + 0x24c))->motionSet;
            st->wreckSet = (u8)(u32)f;
            st->wreckMotion = *(s8 *)&((Wrecker *)*(void **)((u8 *)((QuadzillaRider *)quad->rider) + 0x24c))->motion;
            st->rider400 = *(float *)((u8 *)((QuadzillaRider *)quad->rider) + 0x400);
            st->stateTime = (float)self->stateTime;
            st->raceTime = REC_F32(QUAD_OF(self)->base.base.driver, 0xe4);
            st->bestLap = REC_F32(quad->base.base.driver, 0x4c);
            st->points = REC_F32(quad->base.base.driver, 0x104);
            st->speed = quad->speed;
            st->recFlags = REC_U32(quad->base.base.driver, 8);
            st->player = (s8)self->player;
            st->index = self->index;
        }
        if (self->player == 0)
            st->menu = self->menuByte;
        if (ONLINE(self))
            NetLib_0039e778();
        else if (self->base.mode == 0)
            QuadzillaNetwork_Send(self, 1, 0);
        return 1;
    }
    return 0;
}

/* 0x003076a0 (180 B) i.LINK: this console's state broadcast (now); a
   function-local static's guard is tested first (0x004afc90, its flag
   at 0x00461688; nothing else uses it) */
void QuadzillaNetwork_Send(QuadzillaNetwork *self, s32 now, s32 a2)
{
    static s32 s_unused = 0;                /* 0x004afc90, guarded */
    NetQuadState *st;

    (void)s_unused;
    if (!(now == 0 || (st = g_netPeers[g_netHandle].state) == NULL)) {
        NetRpc_PollStatus();
        if (s_sendAsync == 1)
            NetRpc_SendAsync(g_netSendSocket, st, sizeof(NetQuadState), 0);
        else
            NetRpc_Send(g_netSendSocket, st, sizeof(NetQuadState), 0);
    }
}

/* ---- part b: the remote quads, the pump, the DME's and the connections'
   callbacks ---- */

#define RIDER_S32(r, off)       (*(s32 *)((u8 *)(r) + (off)))
#define RIDER_F32(r, off)       (*(float *)((u8 *)(r) + (off)))
#define RIDER_WRECKER(r)        (*(Wrecker **)((u8 *)(r) + 0x24c))
#define NETCONN_SLOT_UPDATE     0x94    /* the connections' (int) */
#define NETCONN_UPDATE(o, a)    (VIRTUAL_CALL(((GameObject *)(o)), vptr, NETCONN_SLOT_UPDATE, void (*)(GameObject *, s32))( \
                                    (GameObject *)(o), (a)))
#define NET_MAGIC               0xbeadface
#define MSG_U32(off)            (*(u32 *)(g_netMessage + (off)))
#define PUMP_MS                 750     /* the library flushed */
#define PROBE_MS                25000   /* the connections polled */
#define FLT_MAX_                3.4028235e38f

/* the clock in ms, not truncated (OnDmeUpdate's) */
static inline float Timer_MsFloat(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (float)(n * 57600 + c) * 0.0017361111f;
}

/* a filter eased toward target (its gain dt / rate, at most 1) */
static inline float NetFilter_Step(NetFilter *f, float target, float dt)
{
    f->gain = FMIN(dt, f->rate) / f->rate;
    f->value = f->value + f->gain * (target - f->value);
    return f->value;
}

/* a filter set (FLT_MAX: kept) */
/* the filter set to v unless v is the "none" value (inlined) */
static inline void NetFilter_Snap(NetFilter *f, float v)
{
    if (v != FLT_MAX_)
        f->value = v;
}

#define NetFilter_Reset(f, v) \
    { if ((f) != NULL && (v) != FLT_MAX_) (f)->value = (v); }

static inline float Net_Len3(const Vec4 *v)
{
    return SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);
}

static inline float Net_Dist(const Vec4 *v)
{
    return Net_Len3(v);
}

/* 0x00307760 (4724 B) quad (player's, remote) moved from its peer's
   states: the time since the newest arrived, against the two before,
   gives how far along (t; past 1 extrapolated, at most 5) - the position
   (led by the velocity; snapped 24 ft away, else filtered), the heading,
   the velocity, the wheels, the rider and the wreck taken from it. Online
   a state's position is pushed on by the peers' average velocity when it
   arrives (a modem's not) and kept off the ground; i.LINK the result is.
   Whether moved (0: not three states yet) */
int QuadzillaNetwork_ReadQuad(QuadzillaNetwork *self, struct QuadzillaVehicle *quad, s32 player,
                              float dt)
{
    NetQuadState *a;
    NetQuadState *b;
    NetQuadState *c;
    NetQuadState cur;
    NetQuadState *st;
    Vec4 ground;
    float t, lag, span, age, prev, len, k;
    float vx, vy, vz;
    float h;
    float n1, n2;
    float tx, ty, tz;
    s32 fresh;

    if (EVENT() != NULL && EVENT()->field_144 != 0)
        return;                                 /* v0 not set (as the original) */
    if (self->base.mode == 0)
        Net_HoldPackets(1);
    a = NULL;
    b = NULL;
    c = NULL;
    fresh = QuadzillaNetwork_History(self, player, &a, &b, &c);
    if (a->time < 0.0f || b->time < 0.0f || c->time < 0.0f) {
        if (a != NULL) {
            NetFilter_Reset(self->filterX[player], a->posX);
            NetFilter_Reset(self->filterY[player], a->posY);
            NetFilter_Reset(self->filterZ[player], a->posZ);
            NetFilter_Reset(self->filterSteer[player], a->steerAngle);
            NetFilter_Reset(self->filterRiderA[player], a->riderA);
            NetFilter_Reset(self->filterRiderB[player], a->riderB);
        }
        if (self->base.mode == 0)
            Net_HoldPackets(0);
        return 0;
    }
    st = &cur;
    age = (float)Timer_Ms() / 1000.0f - self->recvTime[player][s_head[player]];
    prev = b->time - c->time;
    span = a->time - b->time;
    cur = *b;
    if (fresh) {
        self->field_7c18[player] = age;
        if (self->lag[player] == 0.0f) {
            self->lag[player] = (self->field_7c38[player] + dt) - prev;
            if (self->lag[player] < 0.0f)
                self->lag[player] = 0.0f;
        }
        lag = self->lag[player];
        self->field_7c48[player] = lag;
        if (ONLINE(self)) {
            k = self->base.link == PSXNET_DEVICE_MODEM ? 0.0f : 0.16f;
            vx = (a->velX + b->velX + c->velX) / 3.0f;
            vy = (a->velY + b->velY + c->velY) / 3.0f;
            vz = (a->velZ + b->velZ + c->velZ) / 3.0f;
            a->posX = a->posX + vx * 1.46666f * k;
            a->posY = a->posY + vy * 1.46666f * k;
            a->posZ = a->posZ + vz * 1.46666f * k;
            VEC4_SET(&ground, a->posX, a->posY, a->posZ, 1.0f);
            Terrain_GetGround(quad->base.base.terrain, &ground, NULL, 0, NULL);
            h = a->posY - ground.y;
            if (h < -1.0f) {
                if (h < -3.0f)
                    h = -3.0f;
                a->posY = (ground.y - 0.3f) + h / 3.0f;
            }
        }
    } else {
        lag = self->field_7c48[player] + (age - self->field_7c18[player]);
    }
    t = lag / span;
    if (!(t <= 5.0f)) {
        self->field_7c38[player] = span * 5.0f;
        cur = *a;
        self->lag[player] = 1e-06f;
        t = 5.0f;
    } else if (!(t <= 1.0f)) {
        self->field_7c38[player] = lag;
        cur = *a;
        self->lag[player] = (t - 1.0f) * span;
    } else {
        self->lag[player] = 0.0f;
        self->field_7c38[player] = lag;
    }
    if (t < 0.0f)
        t = 0.0f;
    cur.posX = b->posX + t * (a->posX - b->posX);
    cur.posY = b->posY + t * (a->posY - b->posY);
    cur.posZ = b->posZ + t * (a->posZ - b->posZ);

    /* the heading: a's and b's vectors blended */
    V4 fwdA, upA, fwdB, upB, fwd, up;

    Orientation_ToVectors(&fwdA, &upA, a->yaw, a->pitch, a->roll);
    Orientation_ToVectors(&fwdB, &upB, b->yaw, b->pitch, b->roll);
    fwd.x = fwdB.x + t * (fwdA.x - fwdB.x);
    fwd.y = fwdB.y + t * (fwdA.y - fwdB.y);
    fwd.z = fwdB.z + t * (fwdA.z - fwdB.z);
    up.x = upB.x + t * (upA.x - upB.x);
    up.y = upB.y + t * (upA.y - upB.y);
    up.z = upB.z + t * (upA.z - upB.z);
    n1 = fwd.x * fwd.x + fwd.y * fwd.y + fwd.z * fwd.z;
    if (n1 == 0.0f) {
        (Vec4 &)fwd = s_origin;
    } else {
        float k1 = RSQRTF(1.0f, n1);

        fwd.x *= k1;
        fwd.y *= k1;
        fwd.z *= k1;
    }
    n2 = up.z * up.z + (up.x * up.x + up.y * up.y);
    if (n2 == 0.0f) {
        (Vec4 &)up = s_origin;
    } else {
        float k2 = RSQRTF(1.0f, n2);

        up.x *= k2;
        up.y *= k2;
        up.z *= k2;
    }
    cur.velX = b->velX + t * (a->velX - b->velX);
    cur.velY = b->velY + t * (a->velY - b->velY);
    cur.velZ = b->velZ + t * (a->velZ - b->velZ);
    if (self->base.mode == 0)
        Net_HoldPackets(0);
    if (st == NULL)
        goto fail;

    /* the position: led by the velocity, filtered (snapped when far) */
    Vec4 target, below, d;

    if (self->base.mode == 0) {
        tx = st->velX * 0.11f + st->posX;
        ty = st->velY * 0.06f + st->posY;
        tz = st->velZ * 0.11f + st->posZ;
    } else {
        tx = st->velX * 0.04f + st->posX;
        ty = st->velY * 0.03f + st->posY;
        tz = st->velZ * 0.04f + st->posZ;
    }
    VEC4_SET(&target, tx, ty, tz, 1.0f);
    VEC4_SET(&d, self->field_7af0[player].x - target.x, self->field_7af0[player].y - target.y, self->field_7af0[player].z - target.z, 1.0f);
    if (Net_Dist(&d) > 24.0f) {
        NetFilter_Snap(self->filterX[player], tx);
        NetFilter_Snap(self->filterY[player], ty);
        NetFilter_Snap(self->filterZ[player], tz);
    }
    quad->pos.x = NetFilter_Step(self->filterX[player], tx, dt);
    quad->pos.y = NetFilter_Step(self->filterY[player], ty, dt);
    quad->pos.z = NetFilter_Step(self->filterZ[player], tz, dt);
    ((Vec4 (*)[1])self->field_7af0)[player][0] = quad->pos;
    if (self->base.mode == 0) {
        below = quad->pos;
        Terrain_GetGround(quad->base.base.terrain, &below, NULL, 0, NULL);
        len = quad->pos.y - below.y;
        if (len < -1.0f) {
            if (len < -3.0f)
                len = 3.0f;                     /* 3, not -3 (as the original) */
            quad->pos.y = (below.y - 0.4f) + len / 3.0f;
        }
    }

    /* the rest from the state */
    quad->dir.x = fwd.x;
    quad->dir.y = fwd.y;
    quad->dir.z = fwd.z;
    quad->up.x = up.x;
    quad->up.y = up.y;
    quad->up.z = up.z;
    quad->base.base.body->velocity.x = st->velX;
    quad->base.base.body->velocity.y = st->velY;
    quad->base.base.body->velocity.z = st->velZ;
    quad->base.base.tires[0]->spin = st->tireSpin;
    quad->base.base.tires[1]->spin = st->tireSpin;
    quad->base.base.tires[2]->spin = st->tireSpin;
    quad->base.base.tires[3]->spin = st->tireSpin;
    quad->base.base.body->spin.y = st->spinY;
    quad->base.base.steerAngle = NetFilter_Step(self->filterSteer[player], st->steerAngle, dt);
    RIDER_F32(quad->rider, 0x3c4) = NetFilter_Step(self->filterRiderA[player], st->riderA, dt);
    RIDER_F32(quad->rider, 0x3c8) = NetFilter_Step(self->filterRiderB[player], st->riderB, dt);
    RIDER_S32(quad->rider, 0x408) = st->riderState;
    RIDER_S32(quad->rider, 0x4e4) = st->rider4e4;
    if (RIDER_S32(quad->rider, 0x4e4) != 0xff) {
        self->field_7c08[player] = self->field_7c08[player] + dt;
        RIDER_F32(quad->rider, 0x3fc) = self->field_7c08[player];
    } else {
        self->field_7c08[player] = 0.0f;
    }
    quad->wreckState = st->wreckState;
    RIDER_WRECKER(quad->rider)->motionSet = (float)st->wreckSet;
    quad->base.base.engine->throttle = (float)(s8)st->throttle;
    RIDER_WRECKER(quad->rider)->motion = (s8)st->wreckMotion;
    RIDER_F32(quad->rider, 0x400) = st->rider400;
    RIDER_F32(quad->rider, 0x3cc) = st->crouch;
    quad->base.base.engine->field_4c = st->engineDir;
    quad->speed = st->speed;
    if (player == 0)
        self->startTime = (s32)st->stateTime;
    if (self->active != 0 && SETTINGS()->eventType == EVENT_FREE_RIDE)
        REC_F32(quad->base.base.driver, 0x104) = st->points;
    return 1;
fail:
    return 0;
}

/* 0x003089e0 (1348 B) the pump thread (online): started (g_netStartSema),
   the library flushed every 0.75 s (Medius pumped first) and, online, the
   connections polled every 25 s until stopped (g_netReadySema); each
   answered on g_netDoneSema. The settings' netHost: it runs */
static void QuadzillaNetwork_Pump(void *arg)
{
    u32 next;
    u32 probe;

    for (;;) {
        WaitSema(g_netStartSema);
        SETTINGS()->netHost = 1;
        SignalSema(g_netDoneSema);
        next = Timer_Ms() + PUMP_MS;
        probe = Timer_Ms() - 1;
        do {
            if (next < Timer_Ms()) {
                if (((PSXNetwork *)GAME()->network)->mode == 1) {
                    MediusLib_003b0470();
                    MediusLib_003acd50();
                }
                NetLib_0039e778();
                next = Timer_Ms() + PUMP_MS;
            }
            if (((PSXNetwork *)GAME()->network)->mode == 1 && probe < Timer_Ms()) {
                NETCONN_UPDATE(g_mediusConnection, 0);
                NETCONN_UPDATE(g_mgclConnection, 0);
                probe = Timer_Ms() + PROBE_MS;
            }
        } while (PollSema(g_netReadySema) < 0);
        SETTINGS()->netHost = 0;
        SignalSema(g_netDoneSema);
    }
}

/* 0x00308f30 (300 B) the first time the pump thread made (its semaphores,
   this thread at priority 2, the pump at 0x7e) and started (waiting);
   later, a running pump stopped */
void QuadzillaNetwork_SetupPump(QuadzillaNetwork *self)
{
    ThreadParam tp;
    SemaParam sp;
    s32 mode;

    if (self->field_7f1c == -1) {
        SETTINGS()->netHost = 0;
        sp.maxCount = 1;
        sp.initCount = 0;
        sp.option = 0;
        g_netStartSema = CreateSema(&sp);
        g_netReadySema = CreateSema(&sp);
        g_netDoneSema = CreateSema(&sp);
        ChangeThreadPriority(GetThreadId(), 2);
        tp.stackSize = sizeof(s_pumpStack);
        tp.gpReg = _gp;
        tp.entry = QuadzillaNetwork_Pump;
        tp.stack = s_pumpStack;
        tp.initPriority = 0x7e;
        self->field_7f1c = CreateThread(&tp);
        StartThread(self->field_7f1c, NULL);
    } else {
        mode = ((PSXNetwork *)GAME()->network)->mode;
        if ((mode == 1 || mode == 2) && SETTINGS()->netHost == 1) {
            SignalSema(g_netReadySema);
            WaitSema(g_netDoneSema);
        }
    }
}

/* 0x00309060 (8 B) */
void QuadzillaNetwork_StopPump(QuadzillaNetwork *self)
{
}

/* 0x00309070 (144 B) the network pumped: online, Medius and the two
   connections (arg their slot 0x94's); the library flushed */
void Network_Update(s32 arg)
{
    if (((PSXNetwork *)GAME()->network)->mode == 1) {
        MediusLib_003b0470();
        MediusLib_003acd50();
        if (g_mediusConnection != NULL)
            NETCONN_UPDATE(g_mediusConnection, arg);
        if (g_mgclConnection != NULL)
            NETCONN_UPDATE(g_mgclConnection, arg);
    }
    NetLib_0039e778();
}

/* 0x00309100 (304 B) the UI's message (g_netMessage, 0x2c B) sent while
   connected: online to (size the library's kind), i.LINK broadcast
   (stamped with the magic and this console's address; async: retried
   until sent or refused) */
void Network_SendPacket(s32 to, s32 a1, s32 size)
{
    PSXNetwork *net = (PSXNetwork *)GAME()->network;
    s32 mode = net->mode;
    s32 r;

    if (!(SBIT_OF(net->flags, 0, 3)))
        return;
    if (mode == 1 || mode == 2) {
        if (to >= 0)
            NetLib_00398470(size, to, a1, g_netSession, 0x2c, g_netMessage);
    } else if (mode == 0) {
        NetRpc_PollStatus();
        MSG_U32(0x10) = 0;
        MSG_U32(0) = NET_MAGIC;
        MSG_U32(8) = g_netLocalInfo[0];
        MSG_U32(0xc) = g_netLocalInfo[1];
        if (s_sendAsync == 1) {
            for (;;) {
                r = NetRpc_Send(g_netSendSocket, g_netMessage, 0x2c, 0);
                if (r == 0x34)
                    break;
                if (r == -0x402)
                    break;
            }
        } else {
            NetRpc_Send(g_netSendSocket, g_netMessage, 0x2c, 0);
        }
    }
}

/* 0x00309230 (176 B) a peer's DME object made: its state taken (by the
   state's index) if that peer has none */
void QuadzillaNetwork_OnDmeCreate(s32 id, s32 object)
{
    void *obj;
    NetQuadState *st;
    s32 i;

    if (Net_GetObject(&obj, object) == 0) {
        st = *(NetQuadState **)((u8 *)obj + 0x1c);
        i = (s16)st->index;
        if (g_netPeers[i].state == NULL) {
            g_netPeers[i].state = st;
            g_netPeers[object].field_c = 1;         /* by the object (as the original) */
            g_netPeers[i].id = id;
            g_netPeers[i].object = object;
        }
    }
}

/* 0x003092e0 (48 B) a DME object gone: its peer's state dropped */
void QuadzillaNetwork_OnDmeDestroy(s32 id, s32 object)
{
    if (g_netPeers[object].state != NULL)
        g_netPeers[object].state = NULL;
}

/* 0x00309310 (516 B) a DME object's motion field updated: a peer's
   new state stored as its newest (OnPacket's online half) */
void QuadzillaNetwork_OnDmeUpdate(s32 id, s32 object, s32 field)
{
    void *obj;
    NetQuadState *st;
    NetQuadState *cur;
    NetQuadState *next;
    s32 player;

    if (id == -1)
        return;
    if (Net_GetObject(&obj, object) != 0)
        return;
    if (field != s_fieldA)
        return;
    if (((QuadzillaNetwork *)GAME()->network)->active == 0)
        return;
    if (EVENT() != NULL && EVENT()->field_144 != 0)
        return;
    st = *(NetQuadState **)((u8 *)obj + 0x1c);
    player = st->player;
    if (player == SETTINGS()->local.id)
        return;
    cur = s_history[player][s_head[player]];
    if (cur == NULL)
        return;
    if (cur->time == st->time)
        return;
    if (++s_head[player] >= 5)
        s_head[player] = 0;
    next = s_history[player][s_head[player]];
    if (next == NULL)
        return;
    memcpy(next, st, sizeof(NetQuadState));
    ((float (*)[NET_HISTORY])((QuadzillaNetwork *)GAME()->network)->recvTime)[player][s_head[player]] =
        Timer_MsFloat() / 1000.0f;
    s_count[player]++;
    if (s_count[player] >= 3)
        s_count[player]--;
}

/* 0x00309520 (8 B) a connection callback's failure */
static void QuadzillaNetwork_OnError(s32 status, s32 a1)
{
}

/* 0x00309530 (112 B) the connections' callback: joined (this console's
   address kept; used: it plays) */
void QuadzillaNetwork_OnConnected(s32 addr, s32 used, s32 a2, s32 status)
{
    if (status == 0) {
        SETTINGS()->local.addrA = addr;
        if (used == 1)
            SETTINGS()->local.used = 1;
        SETTINGS()->network = 1;
        Net_SetPlayerActive(0, 1);
    } else {
        QuadzillaNetwork_OnError(status, a2);
    }
}

/* 0x003095a0 (116 B) the connections' callback: left (the peers reset) */
void QuadzillaNetwork_OnDisconnected(s32 a0, s32 a1, s32 a2, s32 status)
{
    if (status != 0) {
        QuadzillaNetwork_OnError(status, a2);
        return;
    }
    SETTINGS()->local.addrA = -1;
    SETTINGS()->local.used = 0;
    QuadzillaSettings_ResetNetwork(SETTINGS());
    SETTINGS()->network = 1;
}

/* 0x00309620 (252 B) the connections' callback: a peer joined - added,
   this console's join message sent to it (the main profile's name and
   pad, the racer, the host flag) */
void QuadzillaNetwork_OnPeerJoined(s32 addrA, s32 addrB, const char *name)
{
    s32 index = -1;
    u8 *profile;

    QuadzillaSettings_AddPeer(SETTINGS(), addrA, addrB, name);
    g_netMessage[4] = 2;
    g_netMessage[5] = 0x18;
    NetLib_003969a0(&index, SETTINGS()->local.addrA);   /* index unused (as the original) */
    MSG_U32(0xc) = SETTINGS()->local.addrB;
    profile = (u8 *)SETTINGS()->profiles[0];
    MSG_U32(0x20) = profile[0x12];
    snprintf((char *)g_netMessage + 0x14, 9, (const char *)SETTINGS()->profiles[0]);
    MSG_U32(0x24) = SETTINGS()->local.id;
    MSG_U32(0x28) = SETTINGS()->local.host;
    Network_SendPacket(addrA, addrB, 0x50);
}

/* 0x00309720 (280 B) the connections' callback: a peer left - removed
   ("Player %s has left the game." during a session), the MGCL
   connection's counts updated */
void QuadzillaNetwork_OnPeerLeft(s32 addrA, s32 addrB)
{
    char msg[0x40];
    char tag[0x10];
    GameObject *info;

    if (QuadzillaSettings_RemovePeer(SETTINGS(), addrA, addrB, tag) != 0 && addrB != 0 &&
        tag[0] != '\0' && ((QuadzillaNetwork *)GAME()->network)->active != 0 &&
        GAME()->event != NULL) {
        snprintf(msg, sizeof(msg), "Player %s has left the game.", tag);
        info = (GameObject *)OVERLAYS()->infoText;
        if (info != NULL)
            QuadzillaInfoText_Show(info, 4.0f, msg, 0, 0, -1.0f, -1);
    }
    if (g_mgclConnection != NULL) {
        *(u16 *)((u8 *)g_mgclConnection + 0x1bc) = (u16)QuadzillaSettings_PeerCount(SETTINGS());
        *(s32 *)((u8 *)g_mgclConnection + 0x1dc) = QuadzillaSettings_PeerCount(SETTINGS());
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043d2b8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043d2d0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043d2e0 */
static const void *PSXNetwork_typeinfo_bases[] = {           /* 0x0043d300 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *PSXNetwork_typeinfo[2] = { "PSXNetwork", PSXNetwork_typeinfo_bases };          /* 0x0043d318 */
static const void *QuadzillaNetwork_typeinfo_bases[] = {     /* 0x0043d320 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)PSXNetwork_typeinfo, 0, 0, 0,
};
static const void *QuadzillaNetwork_typeinfo[2] = { "QuadzillaNetwork", QuadzillaNetwork_typeinfo_bases };    /* 0x0043d340 */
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
void *QuadzillaNetwork_vtable[] = {           /* 0x0045f990 */
    (void *)QuadzillaNetwork_typeinfo, 0, (void *)QuadzillaNetwork_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)QuadzillaNetwork_Initialize,
    (void *)GameObject_TickInactive, (void *)QuadzillaNetwork_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PSXNetwork_Resolve,
};
