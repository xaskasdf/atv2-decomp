/* psx_control.h - PSXControl (TU PSXControl.cpp, 0x152db0-0x1535cf), for
 * the curated TUs: the game's controls on the PS2 pads - up to eight
 * joystick devices on two ports (four each through a multitap) - and its
 * base ControlInterface (TU ControlInterface.cpp, 0x121c40-0x1231af): the
 * devices, the action maps, the axis bindings, the device callbacks and
 * the key events handed to the game.
 */
#ifndef CURATED_PSX_CONTROL_H
#define CURATED_PSX_CONTROL_H

#include "types.h"
#include "curated/input_device.h"     /* InputAxisBinding, KeyboardDevice */

/* an input device as the controls see it (PSXJoystickDevice, 0x71c B; TU
   PSXJoystickDevice.cpp, not curated): its vptr at +0x18 */
typedef struct PSXInputDevice {
    u8          pad0[0x18];
    void      **vptr;               /* +0x018 */
    u8          pad1c[0x69c];
    s32         port;               /* +0x6b8 0, 1 */
    s32         slot;               /* +0x6bc the multitap's, 0 .. 3 */
    u8          pad6c0[0x30];
    s32         connected;          /* +0x6f0 its pad's state (scePadGetState) */
    u8          pad6f4[0x28];
} PSXInputDevice;

/* PSXInputDevice vtable slots (byte offsets from its vptr) */
#define INDEV_SLOT_DTOR         0x0c    /* (short flag) */
#define INDEV_SLOT_INIT         0x10
#define INDEV_SLOT_POLL         0x1c
#define INDEV_SLOT_POLL_DT      0x20    /* (float dt) */
#define INDEV_SLOT_CHANGED      0x54    /* its state changed at the last update */
#define INDEV_SLOT_RESET        0x58
#define INDEV_SLOT_UPDATE       0x60    /* (float dt) */

/* the pad hub (0x10 B, g_padHub; PSXJoystickDevice.cpp): each port's
   multitap connection, the ports read in turn every half second */
typedef struct PSXPadHub {
    s32         multitap[2];        /* +0x0 */
    float       timer;              /* +0x8 */
    s32         next;               /* +0xc the port read next */
#ifdef __cplusplus
    /* the original's constructor (0x00153ab0, compiled from PSXPadHub_ctor; config/symbol_aliases.csv): the
       static initializer 0x0044cf80 builds the hub with it (no destructor) */
    PSXPadHub();
#endif
} PSXPadHub;

extern PSXPadHub *g_padHub;                     /* 0x00404858 */

PSXPadHub *PSXPadHub_ctor(PSXPadHub *self);                                     /* 0x00153ab0 */
s32   PSXPadHub_PortState(PSXPadHub *self, s32 port, s32 force);               /* 0x00153b00 */
void  PSXPadHub_Update(PSXPadHub *self, float dt);                              /* 0x00153b50 */
PSXInputDevice *PSXJoystickDevice_ctor(PSXInputDevice *self, s32 index);        /* 0x00153bc0 */
s32   PSXJoystickDevice_Init(PSXInputDevice *self, s32 port, s32 slot);         /* 0x00153ca0 (returns 1) */

/* an action's device codes (0x7f8 B): the keyboard's, each player's pad's
   and the third device's; -1 unmapped */
#define CONTROL_ACTIONS         51
typedef struct ControlMap {
    s32         keys[CONTROL_ACTIONS];      /* +0x000 */
    s32         pads[8][CONTROL_ACTIONS];   /* +0x0cc */
    s32         other[CONTROL_ACTIONS];     /* +0x72c */
} ControlMap;

/* a key event handed to the game (0x14 B) */
typedef struct ControlEvent {
    s32         code;               /* +0x00 the key or button */
    s32         kind;               /* +0x04 CONTROL_KEYBOARD, _OTHER, _PAD */
    s32         device;             /* +0x08 the pad's */
    s32         state;              /* +0x0c 0 down, 1 up */
    s32         modifiers;          /* +0x10 the keyboard's held ones (0x3f queued) */
} ControlEvent;

#define CONTROL_KEYBOARD        0
#define CONTROL_OTHER           1
#define CONTROL_PAD             2
#define CONTROL_EVENTS          160

/* a device callback: (device, slot, data) */
typedef void (*ControlDeviceFn)(PSXInputDevice *dev, s32 slot, void *data);

/* ControlInterface (vtable 0x451f50 at +0xd20, 0xd24 B) */
typedef struct ControlInterface {
    s32         field_0;            /* +0x000 */
    s32         field_4;            /* +0x004 */
    s32         initialized;        /* +0x008 Init: maps made */
    PSXInputDevice *current;        /* +0x00c the first device */
    PSXInputDevice *devices[8];     /* +0x010 the pads */
    PSXInputDevice *other;          /* +0x030 polled with dt (CONTROL_OTHER) */
    PSXInputDevice *inputs;         /* +0x034 the keyboard (0x18a8 B) */
    s32         addedCount;         /* +0x038 the device-added callbacks */
    s32         addedCapacity;      /* +0x03c */
    void      **addedData;          /* +0x040 */
    ControlDeviceFn *addedFns;      /* +0x044 */
    s32         removedCount;       /* +0x048 the device-removed callbacks */
    s32         removedCapacity;    /* +0x04c */
    void      **removedData;        /* +0x050 */
    ControlDeviceFn *removedFns;    /* +0x054 */
    s32         eventCount;         /* +0x058 cleared each Poll */
    ControlEvent events[CONTROL_EVENTS]; /* +0x05c */
    ControlMap *maps;               /* +0xcdc */
    s32         slotDevice[8];      /* +0xce0 the device on each port's slots in turn */
    s32         deviceSlot[8];      /* +0xd00 the slot each device is on */
    void      **vptr;               /* +0xd20 */
} ControlInterface;

ControlMap *ControlMap_ctor(ControlMap *self);                                  /* 0x00121de0 */
void  ControlMap_Clear(ControlMap *self);                                       /* 0x00121e10 */
void  ControlMap_KeyFor(ControlMap *self, s32 action, s32 *key);                /* 0x00121e60 */
void  ControlMap_Lookup(ControlMap *self, s32 action, s32 *button, s32 player); /* 0x00121ea0 */
void  ControlMap_OtherFor(ControlMap *self, s32 action, s32 *code);             /* 0x00121f00 */
void  ControlMap_Set(ControlMap *self, s32 kind, s32 player, ...);              /* 0x00121f40 */
InputAxisBinding *ControlAxis_ctor(InputAxisBinding *self, float min, float max, float center,
                                   void *owner, float dead, s32 axis);         /* 0x00122020 */
void  ControlAxis_Reset(InputAxisBinding *self);                                /* 0x001220c0 */
void  ControlAxis_SetCodes(InputAxisBinding *self, s32 low, s32 high);          /* 0x00122110 */
InputAxisBinding *ControlAxis_dtor(InputAxisBinding *self, short flag);         /* 0x00122120 */
void  ControlAxis_SetValue(InputAxisBinding *self, float value, float max);     /* 0x00122180 */
void  ControlAxis_Unbind(InputAxisBinding *self);                               /* 0x00122220 */
int   ControlAxis_Poll(InputAxisBinding *self);                                 /* 0x00122270 */
ControlInterface *ControlInterface_ctor(ControlInterface *self);                /* 0x00122390 */
ControlInterface *ControlInterface_dtor(ControlInterface *self, short flag);    /* 0x00122460 */
int   ControlInterface_Init(ControlInterface *self);                            /* 0x001224e0 */
void  ControlInterface_DeviceAdded(ControlInterface *self, PSXInputDevice *dev, s32 slot); /* 0x001227f0 */
void  ControlInterface_DeviceRemoved(ControlInterface *self, PSXInputDevice *dev, s32 slot); /* 0x00122880 */
void  ControlInterface_QueueEvent(ControlInterface *self, s32 code, s32 kind, s32 state,
                                  s32 device);                                 /* 0x00122930 */
int   ControlInterface_Update(ControlInterface *self);                          /* 0x00122ad0 */
void  ControlInterface_Rebind(ControlInterface *self, s32 drain);               /* 0x00122d30 */

/* PSXControl (vtable 0x452ad0 at +0xd20 : ControlInterface, 0xd3c B) */
typedef struct PSXControl {
    ControlInterface base;          /* +0x000 */
    s32         count;              /* +0xd24 devices */
    s32         mapped;             /* +0xd28 the slots in use, at most count */
    s32         portState[2];       /* +0xd2c each port's multitap */
    s32         multitap[2];        /* +0xd34 a port's four slots used (Init's) */
} PSXControl;

PSXControl *PSXControl_ctor(PSXControl *self);                                  /* 0x00152db0 */
PSXControl *PSXControl_dtor(PSXControl *self, short flag);                      /* 0x00152e00 */
int   PSXControl_Init(PSXControl *self, s32 count, s32 multitap0, s32 multitap1); /* 0x00152ef0 */
void  PSXControl_Swap(PSXControl *self, s32 a, s32 b);                          /* 0x001530d0 */
s32   PSXControl_PortState(PSXControl *self, s32 port);                         /* 0x001535a0 */

#endif /* CURATED_PSX_CONTROL_H */
