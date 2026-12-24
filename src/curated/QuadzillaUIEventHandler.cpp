/* QuadzillaUIEventHandler.cpp - curated reconstruction of TU
 * "QuadzillaUIEventHandler.cpp" (0x2ff820-0x2ffbff, asserts at 0x43cc80):
 * the game's page event handler (see curated/quadzilla_ui_event_handler.h).
 * Its Tick reads the network's packets (in a LAN game not yet racing) into
 * the network UI's message list and hands them to the page one at a time,
 * the first one the page takes ending the round. ResourcePack.cpp ends
 * before it; SimpleFollowCam.cpp follows at 0x2ffc00.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#include "curated/quadzilla_ui_event_handler.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_settings.h" /* QuadzillaSettings */
#include "curated/psx_render.h"         /* g_renderer, RT_SLOT_*, Mem_*, memcpy */
#include "curated/psx_network.h"       /* Net_PopPacket, g_netRecvStatus, g_netRecvPacket */
#include "curated/vu0.h"
#include "curated/v4.h"

extern int   NetRpc_StatusFlags(void);                                          /* 0x001cc220 */
extern int   ContainerList_Ptr_Add(ContainerList *self, void *item);            /* 0x002ac430 */
extern void *ContainerList_Ptr_Get(ContainerList *self, s32 i);                 /* 0x002ac510 */
extern GameObject *g_networkUI;                 /* 0x004b7e60 the QuadzillaUINetworkManager */

static const char kFile[] = "QuadzillaUIEventHandler.cpp";

/* the vector header (static initializer 0x00450570; not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a98e0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a98f0 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a9900 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a9910 */

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define UIWEH_VTABLE            (UIWidgetEventHandler_vtable)
#define QUIP_SLOT_ON_PACKET     0xcc    /* 49 (const u8 *packet): a network message (0) */
#define NET_MESSAGE_SIZE        0x2c
#define NET_MESSAGE_MAGIC       0xbeadface
/* the QuadzillaUINetworkManager's messages (ContainerList<u8 *>) */
#define NETUI_MESSAGES          ((ContainerList *)((u8 *)g_networkUI + 0x38))
/* the QuadzillaNetwork's flags (bit 3: a LAN game is open) and mode */
#define NET_FLAGS(n)            (*(s8 *)((u8 *)(n) + 0x5c))
#define NET_MODE(n)             (*(s32 *)((u8 *)(n) + 0x60))

/* 0x002ff820 (56 B) no page yet */
QuadzillaUIEventHandler *QuadzillaUIEventHandler_ctor(QuadzillaUIEventHandler *self, int active)
{
    UIWidgetEventHandler_ctor(&self->base, active);
    self->base.base.vptr = QUIEVENTHANDLER_VTABLE;
    self->page = NULL;
    return self;
}

/* 0x002ff860 (96 B) */
QuadzillaUIEventHandler *QuadzillaUIEventHandler_dtor(QuadzillaUIEventHandler *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QUIEVENTHANDLER_VTABLE;
        UIWidgetEventHandler_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002ff8c0 (80 B) the base's lists; the page, its manager and the
   manager's global one */
QuadzillaUIEventHandler *QuadzillaUIEventHandler_Init(QuadzillaUIEventHandler *self,
                                                      struct QuadzillaUIPage *page,
                                                      struct UIManager *manager)
{
    UIWidgetEventHandler_Init(&self->base, (struct UIPage *)page, manager);
    self->page = page;
    self->manager = manager;
    self->global = manager->global;
    return self;
}

/* 0x002ff910 (492 B) vtable slot 12: with the network UI up and a
   network, the packets read (no mode yet and a LAN game open), each a
   message kept when it has the magic number; the renderer waited for; the
   messages handed to the page, each taken out and freed, until the page
   takes one. Then the children ticked */
int QuadzillaUIEventHandler_Tick(QuadzillaUIEventHandler *self, float dt)
{
    GameObject *net;
    s32 n;
    u8 *msg;
    s32 taken;

    if (g_networkUI != NULL && (net = GAME()->network) != NULL) {
        if (NET_MODE(net) == NETMODE_NONE && ((SBits8 *)&NET_FLAGS(net))->b3) {
            do {
                g_netRecvStatus = NetRpc_StatusFlags();
                n = Net_PopPacket(g_netRecvPacket, 1);
                if (n > 0) {
                    msg = (u8 *)Mem_New(NET_MESSAGE_SIZE, kFile, 56);
                    memcpy(msg, g_netRecvPacket + 8, NET_MESSAGE_SIZE);
                    if (*(u32 *)msg == NET_MESSAGE_MAGIC)
                        ContainerList_Ptr_Add(NETUI_MESSAGES, msg);
                    else
                        Mem_Delete(msg);
                }
            } while (n > 0);
        }
        VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 0);
        VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        for (n = 0; n < NETUI_MESSAGES->count; n++) {
            msg = (u8 *)ContainerList_Ptr_Get(NETUI_MESSAGES, n);
            taken = VIRTUAL_CALL(((GameObject *)self->page), vptr, QUIP_SLOT_ON_PACKET, int (*)(GameObject *, const u8 *))((GameObject *)self->page, msg);
            ContainerList_NetMessage_Remove(NETUI_MESSAGES, msg);
            if (msg != NULL)
                Mem_Delete(msg);
            if (taken != 0)
                break;
        }
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x002ffb00 (8 B) vtable slot 23: the base's */
int QuadzillaUIEventHandler_KeyDown(QuadzillaUIEventHandler *self, struct ControlEvent *ev, s32 a2)
{
    return UIWidgetEventHandler_KeyDown(&self->base, ev, a2);
}

/* 0x002ffb10 (108 B) vtable slot 27: the base's mapping; in a network game
   only pad 0 maps, to the console's own racer (0 when it has none) */
int QuadzillaUIEventHandler_MapKey(QuadzillaUIEventHandler *self, struct ControlEvent *ev, s32 a2,
                                   s32 *pad, s32 *key)
{
    QuadzillaSettings *settings;
    int r = UIWidgetEventHandler_MapKey(&self->base, ev, a2, pad, key);

    if (r != 0) {
        settings = GAME()->settings;
        if (settings->network != 0) {
            if (*pad != 0)
                r = 0;
            else if (settings->local.id < 0)
                *pad = 0;
            else
                *pad = settings->local.id;
        }
    }
    return r;
}

/* 0x002ffb80 (124 B) ContainerList<u8 *>::Remove (emitted here): item
   replaced by the last. 1 if found */
int ContainerList_NetMessage_Remove(ContainerList *self, void *item)
{
    s32 i;

    if (self->count <= 0)
        return 0;
    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item) {
            self->items[i] = self->items[self->count - 1];
            self->count--;
            return 1;
        }
    }
    return 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043ccc8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043cce0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043ccf0 */
static const void *UIWidgetEventHandler_typeinfo_bases[] = { /* 0x0043cd20 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIWidgetEventHandler_typeinfo[2] = { "UIWidgetEventHandler", UIWidgetEventHandler_typeinfo_bases }; /* 0x0043cd38 */
static const void *QuadzillaUIEventHandler_typeinfo_bases[] = { /* 0x0043cd40 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidgetEventHandler_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIEventHandler_typeinfo[2] = { "QuadzillaUIEventHandler", QuadzillaUIEventHandler_typeinfo_bases }; /* 0x0043cd60 */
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
void *QuadzillaUIEventHandler_vtable[] = {    /* 0x0045f850 */
    (void *)QuadzillaUIEventHandler_typeinfo, 0, (void *)QuadzillaUIEventHandler_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaUIEventHandler_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)QuadzillaUIEventHandler_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaUIEventHandler_MapKey,
};
