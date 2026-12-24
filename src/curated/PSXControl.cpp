/* PSXControl.cpp - curated reconstruction of TU "PSXControl.cpp"
 * (0x152db0-0x1535cf, asserts at 0x41f460): PSXControl (see
 * curated/psx_control.h), the controls on the PS2's pads. PSXCamera.cpp
 * ends before it; PSXGame.cpp follows at 0x1535d0. (This file replaces the
 * legacy PSXControl.cpp stubs; their 0x152840-0x152d50 entries were
 * PSXCamera's, curated there.)
 *
 * Init makes the joystick devices and opens the pads: two ports of four
 * slots (a multitap's; without one, the slot 0 only). The slots in use
 * are mapped to the devices in turn (slotDevice, deviceSlot; Swap trades
 * two). Each Poll updates the devices, remaps when a port's multitap comes
 * or goes, and tells the base of the pads plugged in and pulled out.
 *
 * Checked against the disassembly.
 */
#include "curated/psx_control.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* Mem_* */

extern struct PSXKeyboard *PSXKeyboardDevice_ctor(struct PSXKeyboard *self);      /* 0x00155850 */
extern int   scePadPortOpen(int port, int slot, void *buf);                     /* 0x00377580 */
extern int   scePadGetState(int port, int slot);                                /* 0x00377950 */
extern u8    g_padBuffers[2][4][0x100];         /* 0x00486700 libpad's, 64-aligned */

static const char kFile[] = "PSXControl.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
u8 g_padBuffers[2][4][0x100];                       /* 0x00486700 */

#define PSXCONTROL_VTABLE       (PSXControlInterface_vtable)

#define INDEV_CALL(d, slot, T)  VIRTUAL_CALL((d), vptr, (slot), T)

void  PSXControl_Remap(PSXControl *self);
int   PSXControl_CheckConnections(PSXControl *self);

/* 0x00152db0 (80 B) */
PSXControl *PSXControl_ctor(PSXControl *self)
{
    ControlInterface_ctor(&self->base);
    self->base.vptr = PSXCONTROL_VTABLE;
    self->count = 0;
    self->portState[0] = 0;
    self->portState[1] = 0;
    self->multitap[0] = 1;
    self->multitap[1] = 1;
    return self;
}

/* 0x00152e00 (240 B) vtable slot 0 */
PSXControl *PSXControl_dtor(PSXControl *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = PSXCONTROL_VTABLE;
        if (self->base.inputs != NULL)
            if (self->base.inputs != NULL)                 /* delete: its own test */
                INDEV_CALL(self->base.inputs, INDEV_SLOT_DTOR, void (*)(PSXInputDevice *, short))(self->base.inputs, 1);
        for (i = 0; i < self->count; i++) {
            if (self->base.devices[i] != NULL)
                if (self->base.devices[i] != NULL)                 /* delete: its own test */
                    INDEV_CALL(self->base.devices[i], INDEV_SLOT_DTOR,
                               void (*)(PSXInputDevice *, short))(self->base.devices[i], 1);
        }
        ControlInterface_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00152ef0 (480 B) count joystick devices; the pads opened (both
   ports' four slots); the ports' multitaps read and the slots mapped; the
   other input devices made; the base's Init's answer (1) */
int PSXControl_Init(PSXControl *self, s32 count, s32 multitap0, s32 multitap1)
{
    s32 i;
    PSXInputDevice *d;

    self->multitap[0] = multitap0;
    self->multitap[1] = multitap1;
    self->count = count;
    for (i = 0; i < count; i++) {
        d = (PSXInputDevice *)Mem_New(sizeof(PSXInputDevice), kFile, 59);
        if (d != NULL)
            d = PSXJoystickDevice_ctor(d, i);
        PSXJoystickDevice_Init(d, 1, 3);                    /* (remapped later) */
        self->base.devices[i] = d;
    }
    scePadPortOpen(0, 0, g_padBuffers[0][0]);
    scePadPortOpen(0, 1, g_padBuffers[0][1]);
    scePadPortOpen(0, 2, g_padBuffers[0][2]);
    scePadPortOpen(0, 3, g_padBuffers[0][3]);
    scePadPortOpen(1, 0, g_padBuffers[1][0]);
    scePadPortOpen(1, 1, g_padBuffers[1][1]);
    scePadPortOpen(1, 2, g_padBuffers[1][2]);
    scePadPortOpen(1, 3, g_padBuffers[1][3]);
    self->base.current = self->base.devices[0];
    self->portState[0] = PSXPadHub_PortState(g_padHub, 0, 1);
    self->portState[1] = PSXPadHub_PortState(g_padHub, 1, 1);
    PSXControl_Remap(self);
    d = (PSXInputDevice *)Mem_New(0x18a8, kFile, 82);
    self->base.inputs = (d != NULL) ? (PSXInputDevice *)PSXKeyboardDevice_ctor((struct PSXKeyboard *)d) : d;
    INDEV_CALL(self->base.inputs, INDEV_SLOT_INIT, void (*)(PSXInputDevice *))(self->base.inputs);
    return ControlInterface_Init(&self->base);
}

/* 0x001530d0 (160 B) the devices on slots a and b traded (b's device
   onto a's slot, a's onto b's), both reset */
void PSXControl_Swap(PSXControl *self, s32 a, s32 b)
{
    s32 slotB = self->base.deviceSlot[b];
    s32 devA = self->base.slotDevice[a];

    self->base.slotDevice[a] = b;
    self->base.slotDevice[slotB] = devA;
    self->base.deviceSlot[b] = a;
    self->base.deviceSlot[devA] = slotB;
    PSXControl_Remap(self);
    INDEV_CALL(self->base.devices[a], INDEV_SLOT_RESET, void (*)(PSXInputDevice *))(self->base.devices[a]);
    INDEV_CALL(self->base.devices[slotB], INDEV_SLOT_RESET,
               void (*)(PSXInputDevice *))(self->base.devices[slotB]);
}

/* 0x00153170 (384 B) ControlInterface vtable slot 2: the devices polled,
   remapped when a port's multitap came or went, the pads plugged in and
   pulled out reported, the devices updated (a change rebinds) and the
   base updated */
int PSXControl_Poll(PSXControl *self, float dt)
{
    PSXInputDevice *d;
    s32 port0, port1, any, i;

    self->base.eventCount = 0;
    if (self->base.inputs != NULL)
        INDEV_CALL(self->base.inputs, INDEV_SLOT_POLL, void (*)(PSXInputDevice *))(self->base.inputs);
    if (self->base.other != NULL)
        INDEV_CALL(self->base.other, INDEV_SLOT_POLL_DT, void (*)(PSXInputDevice *, float))(
            self->base.other, dt);
    PSXPadHub_Update(g_padHub, dt);
    port0 = PSXPadHub_PortState(g_padHub, 0, 0);
    port1 = PSXPadHub_PortState(g_padHub, 1, 0);
    if (self->portState[0] != port0 || self->portState[1] != port1) {
        self->portState[0] = port0;
        self->portState[1] = port1;
        PSXControl_Remap(self);
    }
    PSXControl_CheckConnections(self);
    any = 0;
    for (i = 0; i < self->mapped; i++) {
        d = self->base.devices[i];
        if (d != NULL) {
            INDEV_CALL(d, INDEV_SLOT_UPDATE, void (*)(PSXInputDevice *, float))(d, dt);
            if (INDEV_CALL(self->base.devices[i], INDEV_SLOT_CHANGED, int (*)(PSXInputDevice *))(
                    self->base.devices[i]))
                any = 1;
        }
    }
    if (any)
        ControlInterface_Rebind(&self->base, 0);
    ControlInterface_Update(&self->base);
    return 1;
}

/* the next slot's device given its port and slot (inlined, eight times) */
static inline void PSXControl_MapSlot(PSXControl *self, s32 port, s32 slot)
{
    PSXInputDevice *d = self->base.devices[self->base.slotDevice[self->mapped]];

    if (d != NULL) {
        d->port = port;
        self->base.devices[self->base.slotDevice[self->mapped]]->slot = slot;
    }
    self->mapped++;
}

/* 0x001532f0 (480 B) the slots in use mapped in turn: a port's four with
   its multitap there and wanted, else its first; at most count */
void PSXControl_Remap(PSXControl *self)
{
    s32 slot;

    self->mapped = 0;
    if (self->portState[0] != 0 && self->multitap[0] != 0) {
        for (slot = 0; slot < 4; slot++)
            PSXControl_MapSlot(self, 0, slot);
    } else {
        PSXControl_MapSlot(self, 0, 0);
    }
    if (self->portState[1] != 0 && self->multitap[1] != 0) {
        for (slot = 0; slot < 4; slot++)
            PSXControl_MapSlot(self, 1, slot);
    } else {
        PSXControl_MapSlot(self, 1, 0);
    }
    self->mapped = (self->count > self->mapped) ? self->mapped : self->count;
}

/* 0x001534d0 (208 B) each mapped device's pad state read; the base told
   of each plugged in or pulled out since */
int PSXControl_CheckConnections(PSXControl *self)
{
    PSXInputDevice *d;
    s32 was, i;

    for (i = 0; i < self->mapped; i++) {
        d = self->base.devices[self->base.slotDevice[i]];
        was = d->connected;
        d->connected = scePadGetState(d->port, d->slot);
        if (d->connected == 0 && was != 0)
            ControlInterface_DeviceRemoved(&self->base, d, i);
        if (was == 0 && d->connected != 0)
            ControlInterface_DeviceAdded(&self->base, d, i);
    }
    return 1;
}

/* 0x001535a0 (36 B) a port's multitap state */
s32 PSXControl_PortState(PSXControl *self, s32 port)
{
    return (port == 1) ? self->portState[1] : self->portState[0];
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *ControlInterface_typeinfo[2] = { "ControlInterface", 0 };    /* 0x0041f4a8 */
static const void *PSXControlInterface_typeinfo_bases[] = {  /* 0x0041f4b0 */
    (void *)ControlInterface_typeinfo, 0, 0, 0,
};
static const void *PSXControlInterface_typeinfo[2] = { "PSXControlInterface", PSXControlInterface_typeinfo_bases }; /* 0x0041f4c0 */
int ControlInterface_AnyPressed(struct ControlInterface *, int, int);
int ControlInterface_IsHeld(struct ControlInterface *, int, int, int, int);
int ControlInterface_IsPressed(struct ControlInterface *, int, int, int, int);
int ControlInterface_PadHeld(struct ControlInterface *, int, int);
int ControlInterface_PadPressed(struct ControlInterface *, int, int);
void *PSXControlInterface_vtable[] = {        /* 0x00452ad0 */
    (void *)PSXControlInterface_typeinfo, 0, (void *)PSXControl_dtor, (void *)ControlInterface_Init,
    (void *)PSXControl_Poll, (void *)ControlInterface_IsHeld, (void *)ControlInterface_IsPressed,
    (void *)ControlInterface_AnyPressed, (void *)ControlInterface_PadHeld,
    (void *)ControlInterface_PadPressed,
};
