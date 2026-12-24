/* PSXJoystickDevice.cpp - curated reconstruction of the code at
 * 0x153a10-0x153c9f (no asserts; our name, after its last class): the PS2
 * input device base (vtable 0x452ba0 at +0x18 : InputDevice), the pad hub
 * (g_padHub, the ports' multitap connections polled in turn) and
 * PSXJoystickDevice (vtable 0x452be0 at +0x18 : JoystickDevice, 0x71c B,
 * see curated/psx_control.h), a pad on a port's slot. The bases are in
 * InputDevice.cpp (curated/input_device.h). PSXGame.cpp ends before it;
 * PSXInputDeviceType.cpp follows at 0x153ca0. (The readable dump groups
 * the first three functions with PSXGame.)
 *
 * Checked against the disassembly.
 */
#include "curated/psx_control.h"
#include "curated/vtables.h"
#include "curated/input_device.h"       /* InputDevice, JoystickDevice */
#include "curated/psx_render.h"         /* Mem_* */

/* the pad hub (the static initializer 0x0044cf80 builds it) */
PSXPadHub g_padHubObject;                        /* 0x00486f00 */
PSXPadHub *g_padHub = &g_padHubObject;           /* 0x00404858 */

extern int   sceMtapGetConnection(int port);                                    /* 0x00378928 */

#define PSXDEVICE_VTABLE        (PSXInputDevice_vtable)
#define PSXJOYSTICK_VTABLE      (PSXJoystickDevice_vtable)

/* 0x00153a10 (64 B) the PS2 input device base */
InputDevice *PSXDevice_ctor(InputDevice *self, s32 kind)
{
    InputDevice_ctor(self, kind);
    self->vptr = PSXDEVICE_VTABLE;
    return self;
}

/* 0x00153a50 (96 B) its vtable slot 1 */
InputDevice *PSXDevice_dtor(InputDevice *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXDEVICE_VTABLE;
        InputDevice_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00153ab0 (80 B) */
PSXPadHub *PSXPadHub_ctor(PSXPadHub *self)
{
    self->multitap[0] = sceMtapGetConnection(0);
    self->multitap[1] = sceMtapGetConnection(1);
    self->next = 0;
    self->timer = 0.0f;
    return self;
}

/* 0x00153b00 (80 B) port's multitap connection (read now with force) */
s32 PSXPadHub_PortState(PSXPadHub *self, s32 port, s32 force)
{
    if (force)
        self->multitap[port] = sceMtapGetConnection(port);
    return self->multitap[port];
}

/* 0x00153b50 (112 B) every half second the next port read */
void PSXPadHub_Update(PSXPadHub *self, float dt)
{
    self->timer = self->timer + dt;
    if (self->timer < 0.5f)
        return;
    self->multitap[self->next] = sceMtapGetConnection(self->next);
    self->next = 1 - self->next;
    self->timer = 0.0f;
}

/* the flags byte (+0x6b4): bit 0 the direction flip, bits 1-2 the PS2 mode */
typedef struct JoyFlags {
    u8 flipped : 1;
    u8 mode : 2;
} JoyFlags;

/* 0x00153bc0 (128 B) the joystick on device index's pad */
PSXInputDevice *PSXJoystickDevice_ctor(PSXInputDevice *self, s32 index)
{
    u8 *p = (u8 *)self;

    JoystickDevice_ctor((JoystickDevice *)self, index);
    self->vptr = PSXJOYSTICK_VTABLE;
    *(s32 *)(p + 0x6c0) = 0;
    *(s32 *)(p + 0x6c4) = 0;
    ((JoyFlags *)(p + 0x6b4))->mode = 2;
    *(s32 *)(p + 0x6ec) = 4;
    *(s32 *)(p + 0x6f8) = 0;
    *(s32 *)(p + 0x6fc) = 0;
    *(s32 *)(p + 0x700) = 0;
    *(s32 *)(p + 0x704) = 0;
    *(s32 *)(p + 0x708) = 0;
    *(s32 *)(p + 0x70c) = 0;
    return self;
}

/* 0x00153c40 (96 B) its vtable slot 1 */
PSXInputDevice *PSXJoystickDevice_dtor(PSXInputDevice *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXJOYSTICK_VTABLE;
        JoystickDevice_dtor((JoystickDevice *)self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *InputDevice_typeinfo[2] = { "InputDevice", 0 };         /* 0x0041f568 */
static const void *PSXInputDevice_typeinfo_bases[] = {       /* 0x0041f570 */
    (void *)InputDevice_typeinfo, 0, 0, 0,
};
static const void *PSXInputDevice_typeinfo[2] = { "PSXInputDevice", PSXInputDevice_typeinfo_bases };      /* 0x0041f580 */
void *PSXInputDevice_vtable[] = {             /* 0x00452ba0 */
    (void *)PSXInputDevice_typeinfo, 0, 0, (void *)PSXDevice_dtor,
};
