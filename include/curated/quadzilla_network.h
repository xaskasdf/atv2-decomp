/* quadzilla_network.h - the game's network (TU QuadzillaNetwork.cpp,
 * 0x304bd0-0x30983f), for the curated TUs: QuadzillaNetwork, a PSXNetwork
 * (curated/psx_network.h) that shares the racers - each console's quad
 * state (NetQuadState) sent each frame (i.LINK packets, or a DME object
 * online), the last five received from each peer, their flags (the
 * event's handshakes), the remote quads moved from them (filtered and
 * extrapolated).
 */
#ifndef CURATED_QUADZILLA_NETWORK_H
#define CURATED_QUADZILLA_NETWORK_H

#include "curated/psx_network.h"

#ifndef CURATED_VEC4_DEFINED
#define CURATED_VEC4_DEFINED
typedef struct Vec4 {
    float x, y, z, w;
#ifdef __MWERKS__
    /* the original's vector assignment: one 128-bit copy (lq/sq) */
    struct Vec4 &operator=(const struct Vec4 &o)
    {
        typedef unsigned int Q __attribute__((mode(TI)));

        *(Q *)this = *(const Q *)&o;
        return *this;
    }
#endif
}
#if defined(__MWERKS__) && defined(CURATED_VEC4_ALIGNED)
__attribute__((aligned(16)))           /* the original type (by-value copies: lq/sq block moves); a
                                          TU opts in: structs such as CollisionObject (0xc8 B) hold
                                          another, unaligned 4-float type our headers call Vec4 too */
#endif
Vec4;
#include "curated/vec4_arg.h"
#endif

struct QuadzillaVehicle;

/* a quad's state on the network (0x74 B; the DME object "VechicleInfo") */
typedef struct NetQuadState {
    float       time;               /* +0x00 s, the sender's clock (-1: none) */
    float       posX;               /* +0x04 */
    float       posY;
    float       posZ;
    float       pitch;              /* +0x10 */
    float       yaw;                /* +0x14 */
    float       roll;               /* +0x18 */
    float       velX;               /* +0x1c the body's */
    float       velY;
    float       velZ;
    s16         flags;              /* +0x28 NETF_* (the event's handshakes) */
    float       tireSpin;           /* +0x2c */
    float       spinY;              /* +0x30 the body's yaw spin */
    float       steerAngle;         /* +0x34 */
    float       riderA;             /* +0x38 the rider's +0x3c4 */
    float       riderB;             /* +0x3c the rider's +0x3c8 */
    u8          riderState;         /* +0x40 the rider's +0x408 */
    u8          rider4e4;           /* +0x41 */
    u8          wreckState;         /* +0x42 */
    u8          wreckSet;           /* +0x43 the wrecker's motion set */
    s8          wreckMotion;        /* +0x44 (lb) */
    float       rider400;           /* +0x48 */
    float       crouch;             /* +0x4c */
    float       engineDir;          /* +0x50 the engine's field_4c */
    float       raceTime;           /* +0x54 the record's +0xe4 */
    float       bestLap;            /* +0x58 +0x4c */
    float       points;             /* +0x5c +0x104 */
    float       speed;              /* +0x60 */
    float       stateTime;          /* +0x64 SendState's time */
    s32         player;             /* +0x68 the sender's racer */
    u32         recFlags;           /* +0x6c the record's flags (low word) */
    s16         index;              /* +0x70 */
    u8          menu;               /* +0x72 the host's menu byte */
    s8          throttle;           /* +0x73 */
} NetQuadState;

/* a value eased toward its target (0x14 B) */
typedef struct NetFilter {
    float       value;              /* +0x00 */
    float       rate;               /* +0x04 0.2 the position's, 0.1 the others' */
    float       gain;               /* +0x08 1 */
    float       max;                /* +0x0c FLT_MAX */
    float       min;                /* +0x10 -FLT_MAX */
} NetFilter;

/* a DME field group's update settings (0x18 B) */
typedef struct NetSyncDesc {
    s32         kind;               /* +0x00 0x42, 0x85, 0x10a */
    s32         priority;           /* +0x04 */
    double      period;             /* +0x08 s (0.05, 0.01) */
    u8          size;               /* +0x10 0x10 */
    u8          pad11[7];
} NetSyncDesc;

/* a peer (0x14 B) */
typedef struct NetPeerState {
    s32         id;                 /* +0x00 (-1) */
    s32         object;             /* +0x04 its DME object (-1) */
    NetQuadState *state;            /* +0x08 the one sent */
    s32         field_c;            /* +0x0c */
    s32         field_10;           /* +0x10 */
} NetPeerState;

#define NET_HISTORY             5

/* QuadzillaNetwork (vtable 0x45f990 : PSXNetwork, 0x7f40 B) */
typedef struct QuadzillaNetwork {
    PSXNetwork  base;               /* +0x0000 */
    struct QuadzillaVehicle **vehicles; /* +0x7a80 SetVehicles' (the racers') */
    s32         player;             /* +0x7a84 this console's racer */
    NetQuadState *localState;       /* +0x7a88 i.LINK's (0x74 B) */
    NetFilter  *filterX[4];         /* +0x7a8c a peer's position */
    NetFilter  *filterY[4];         /* +0x7a9c */
    NetFilter  *filterZ[4];         /* +0x7aac */
    NetFilter  *filterSteer[4];     /* +0x7abc */
    NetFilter  *filterRiderA[4];    /* +0x7acc */
    NetFilter  *filterRiderB[4];    /* +0x7adc */
    u8          pad7aec[4];
    Vec4        field_7af0[4];      /* +0x7af0 */
    NetSyncDesc syncs[3];           /* +0x7b30 */
    s32         dmeObject;          /* +0x7b78 "VechicleInfo" */
    s32         fieldIndex;         /* +0x7b7c the fields' handles */
    s32         fieldFloats[8];     /* +0x7b80 */
    s32         fieldPlayer;        /* +0x7ba0 */
    s32         fieldFlags;         /* +0x7ba4 */
    u8          pad7ba8[0x10];
    s32         fieldMenu;          /* +0x7bb8 */
    u8          pad7bbc[4];
    s32         fieldThrottle;      /* +0x7bc0 */
    s32         leaving;            /* +0x7bc4 Leave: the session left (online) */
    s32         leaveCount;         /* +0x7bc8 (50) */
    s32         clearCount;         /* +0x7bcc frames before the flags sent are cleared */
    s16         flags;              /* +0x7bd0 NETF_* sent */
    s16         index;              /* +0x7bd2 */
    float       lastSendTime;       /* +0x7bd4 */
    s32         field_7bd8[4];      /* +0x7bd8 */
    s32         field_7be8;         /* +0x7be8 */
    s32         stateTime;          /* +0x7bec SendState's time */
    float       lag[4];             /* +0x7bf0 a peer's (ReadQuad) */
    s64         nextWarning;        /* +0x7c00 ms, the i.LINK warning's next (-1) */
    float       field_7c08[4];      /* +0x7c08 */
    float       field_7c18[4];      /* +0x7c18 */
    float       field_7c28[4];      /* +0x7c28 */
    float       field_7c38[4];      /* +0x7c38 */
    float       field_7c48[4];      /* +0x7c48 */
    u8          pad7c58[0x240];
    float       recvTime[4][NET_HISTORY]; /* +0x7e98 s, each history entry's arrival */
    s32         field_7ee8;         /* +0x7ee8 Initialize's 0x18 (Net_Update's) */
    s32         field_7eec[4];      /* +0x7eec */
    u8          pad7efc[4];
    u8          menuByte;           /* +0x7f00 the host's menu (sent; clients read it) */
    u8          pad7f01[3];
    s32         active;             /* +0x7f04 the session's state sent */
    s32         menu;               /* +0x7f08 a menu up here */
    s32         startTime;          /* +0x7f0c the host's start (ms; 0 none) */
    s64         lastHeard;          /* +0x7f10 ms, the last packet (-1) */
    s32         iLinkError;         /* +0x7f18 no packet for 15 s */
    s32         field_7f1c;         /* +0x7f1c (-1) */
    u8          pad7f20[0x20];
} QuadzillaNetwork;

/* the event's handshakes (NetQuadState.flags) */
#define NETF_READY              0x0001
#define NETF_START              0x0002
#define NETF_04                 0x0004
#define NETF_08                 0x0008
#define NETF_10                 0x0010
#define NETF_MENU               0x0040

extern NetPeerState g_netPeers[4];              /* 0x004aeb70 */
extern s32   g_netStartSema;                    /* 0x004aec30 the pump thread started */
extern s32   g_netReadySema;                    /* 0x004aec38 the pump thread stopped */
extern s32   g_netDoneSema;                     /* 0x004aec40 the pump thread's answer */

QuadzillaNetwork *QuadzillaNetwork_ctor(QuadzillaNetwork *self, int active);    /* 0x00304f90 */
QuadzillaNetwork *QuadzillaNetwork_dtor(QuadzillaNetwork *self, short flag);    /* 0x003050b0 */
GameObject *QuadzillaNetwork_Initialize(QuadzillaNetwork *self);                /* 0x00305280 */
void  QuadzillaNetwork_AllocPlayers(QuadzillaNetwork *self, s32 mode);          /* 0x00305290 */
void  QuadzillaNetwork_FreePlayers(QuadzillaNetwork *self);                     /* 0x00305640 */
int   QuadzillaNetwork_Connect(QuadzillaNetwork *self, s32 config);             /* 0x00305810 */
void  QuadzillaNetwork_InitBuffers(QuadzillaNetwork *self);                     /* 0x00305830 */
int   QuadzillaNetwork_RegisterSync(QuadzillaNetwork *self);                    /* 0x00305870 */
int   QuadzillaNetwork_Close(QuadzillaNetwork *self);                           /* 0x00305c40 */
void  QuadzillaNetwork_SetPlayer(QuadzillaNetwork *self, s32 player);           /* 0x00305c80 */
int   QuadzillaNetwork_SetVehicles(QuadzillaNetwork *self, struct QuadzillaVehicle **vehicles); /* 0x00305dd0 */
int   QuadzillaNetwork_CreateLocalState(QuadzillaNetwork *self, s32 handle, s32 owner); /* 0x00305ee0 */
int   QuadzillaNetwork_CreateState(QuadzillaNetwork *self, s32 handle);         /* 0x00305f00 */
void  QuadzillaNetwork_Poll(QuadzillaNetwork *self);                            /* 0x003065e0 */
int   QuadzillaNetwork_Tick(QuadzillaNetwork *self, float dt);                  /* 0x00306610 */
s32   QuadzillaNetwork_PeerValue(QuadzillaNetwork *self, s32 i);                /* 0x00306be0 */
void  QuadzillaNetwork_EventBegun(QuadzillaNetwork *self);                      /* 0x00306bf0 */
void  QuadzillaNetwork_ResetPlayer(QuadzillaNetwork *self, s32 player);         /* 0x00306c40 */
int   QuadzillaNetwork_History(QuadzillaNetwork *self, s32 player, NetQuadState **a,
                               NetQuadState **b, NetQuadState **c);             /* 0x00306cc0 */
NetQuadState *QuadzillaNetwork_Latest(QuadzillaNetwork *self, s32 player);      /* 0x00306da0 */
int   QuadzillaNetwork_AllFlag(QuadzillaNetwork *self, u32 flag);               /* 0x00306de0 */
int   QuadzillaNetwork_HostFlag(QuadzillaNetwork *self, u32 flag);              /* 0x00306e90 */
void  QuadzillaNetwork_SetSync(QuadzillaNetwork *self, s32 flags);              /* 0x00306f20 */
int   QuadzillaNetwork_CanStart(QuadzillaNetwork *self);                        /* 0x00306f30 */
int   QuadzillaNetwork_PeerFlag(QuadzillaNetwork *self, s32 player, u32 flag, s32 clear); /* 0x00306fa0 */
void  QuadzillaNetwork_SendState(QuadzillaNetwork *self, s32 state, s32 replace, s32 time); /* 0x00307090 */
void  QuadzillaNetwork_ClearState(QuadzillaNetwork *self, s32 state);          /* 0x00307120 */
void  QuadzillaNetwork_CopyResults(QuadzillaNetwork *self, struct QuadzillaVehicle *quad); /* 0x00307140 */
void  QuadzillaNetwork_Leave(QuadzillaNetwork *self);                           /* 0x003071a0 */
s32   QuadzillaNetwork_SendQuad(QuadzillaNetwork *self, struct QuadzillaVehicle *quad, float dt); /* 0x003071c0 */
void  QuadzillaNetwork_Send(QuadzillaNetwork *self, s32 now, s32 a2);           /* 0x003076a0 */
int   QuadzillaNetwork_ReadQuad(QuadzillaNetwork *self, struct QuadzillaVehicle *quad, s32 player,
                                float dt);                                    /* 0x00307760 */
void  QuadzillaNetwork_SetupPump(QuadzillaNetwork *self);                       /* 0x00308f30 */
void  QuadzillaNetwork_StopPump(QuadzillaNetwork *self);                        /* 0x00309060 */
void  Network_Update(s32 arg);                                                  /* 0x00309070 */
void  Network_SendPacket(s32 to, s32 a1, s32 size);                             /* 0x00309100 */
void  QuadzillaNetwork_OnDmeCreate(s32 id, s32 object);                         /* 0x00309230 */
void  QuadzillaNetwork_OnDmeDestroy(s32 id, s32 object);                        /* 0x003092e0 */
void  QuadzillaNetwork_OnDmeUpdate(s32 id, s32 object, s32 field);              /* 0x00309310 */
void  QuadzillaNetwork_OnConnected(s32 addr, s32 used, s32 a2, s32 status);    /* 0x00309530 */
void  QuadzillaNetwork_OnDisconnected(s32 a0, s32 a1, s32 a2, s32 status);     /* 0x003095a0 */
void  QuadzillaNetwork_OnPeerJoined(s32 addrA, s32 addrB, const char *name);   /* 0x00309620 */
void  QuadzillaNetwork_OnPeerLeft(s32 addrA, s32 addrB);                        /* 0x00309720 */

/* QuadzillaNetworkCallbacks.cpp (0x309840-0x30a9bf): the libraries' callbacks
   (r: the reply, its status at +0x18) */
s32   NetCallback_QueueMessage(s32 a0, s32 a1, s32 a2, const void *data);       /* 0x00309840 */
void  NetCallback_PeerPing(s32 status, const char *name, s32 value);          /* 0x003098f0 */
void  NetCallback_PeerJoined(void);                                             /* 0x003099c0 */
void  NetCallback_PeerLeft(s32 addrA, s32 addrB);                               /* 0x003099e0 */
void  NetCallback_HostChanged(s32 addrA, s32 addrB);                            /* 0x00309b10 */
void  NetCallback_ListEvent(s32 a0, s32 a1, s32 a2, const u8 *r);               /* 0x00309c00 */
void  NetCallback_ChatMessage(s32 a0, s32 a1, s32 a2, const u8 *r);            /* 0x00309c70 */
void  NetCallback_None(void);                                                   /* 0x00309d20 */
void  NetCallback_None2(void);                                                  /* 0x00309d30 */
void  NetCallback_MgclSession(s32 a0, s32 a1, s32 a2, const u8 *r);            /* 0x00309d40 */
void  NetCallback_MediusConnected(s32 handle);                                  /* 0x00309d60 */
void  NetCallback_MediusName(s32 a0, s32 a1, s32 a2, const u8 *r);             /* 0x00309dc0 */
void  NetCallback_MediusLogin(s32 a0, s32 a1, s32 a2, const u8 *r);            /* 0x00309e40 */
void  NetCallback_GameList(s32 a0, s32 a1, s32 a2, const u8 *r);               /* 0x0030a030 */
void  NetCallback_MediusJoined(s32 a0, s32 a1, s32 a2, const u8 *r);           /* 0x0030a120 */
void  NetCallback_MediusAccount(s32 a0, s32 a1, s32 a2, const u8 *r);          /* 0x0030a160 */
void  NetCallback_LobbyBoth(s32 a0, s32 a1, s32 a2, const u8 *r);              /* 0x0030a200 */
void  NetCallback_LobbyFirst(s32 a0, s32 a1, s32 a2, const u8 *r);             /* 0x0030a310 */
void  NetCallback_MediusLogoff(s32 a0, s32 a1, s32 a2, const u8 *r);           /* 0x0030a370 */
void  NetCallback_Policy(s32 a0, s32 a1, s32 a2, const u8 *r);                 /* 0x0030a3c0 */
void  NetCallback_Announcements(s32 a0, s32 a1, s32 a2, const u8 *r);          /* 0x0030a430 */
void  NetCallback_MgclJoin(s32 a0, s32 a1, s32 a2, const u8 *r);               /* 0x0030a4e0 */
void  NetCallback_MgclConnected(s32 handle);                                    /* 0x0030a5a0 */
void  NetCallback_MgclName(s32 a0, s32 a1, s32 a2, const u8 *r);               /* 0x0030a5f0 */
void  NetCallback_MgclLogin(s32 a0, s32 a1, s32 a2, const u8 *r);              /* 0x0030a690 */
s8    NetCallback_MgclJoinRequest(s32 a0, s32 a1, s32 a2, const char *name);    /* 0x0030a770 */
void  NetCallback_MgclStatus(s32 a0, s32 a1, s32 a2, const u8 *r);             /* 0x0030a840 */
void  NetCallback_MgclEnded(s32 a0, s32 a1, s32 a2, const u8 *r);              /* 0x0030a860 */

#endif /* CURATED_QUADZILLA_NETWORK_H */
