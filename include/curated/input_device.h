/* input_device.h - curated: the input device bases (TU InputDevice.cpp,
 * 0x136760-0x137c7f): InputDevice, and JoystickDevice and KeyboardDevice
 * over the PS2 device base (PSXJoystickDevice.cpp's PSXDevice); their PS2
 * classes (PSXJoystickDevice, PSXKeyboardDevice) are in
 * PSXInputDeviceType.cpp. The vptr sits at +0x18.
 */
#ifndef CURATED_INPUT_DEVICE_H
#define CURATED_INPUT_DEVICE_H

#include "curated/game_object.h"        /* ContainerList, types */

/* a button definition (12 B; filled by the PS2 classes) */
typedef struct InputButtonDef {
    u8          flags;              /* +0x0 1 present, 2 pressure sensitive */
    u8          pad1[3];
    s32         dataIndex;          /* +0x4 */
    u16         mask;               /* +0x8 */
    u8          padA[2];
} InputButtonDef;

#define INPUT_BUTTON_PRESSURE   0x02

/* a button's or key's state (0x18 B) */
typedef struct InputButton {
    s32         down;               /* +0x00 1 pressed */
    float       value;              /* +0x04 0 .. 1 */
    u32         times[4];           /* +0x08 ms stamps of its changes */
} InputButton;

/* an axis sample (8 B) */
typedef struct InputAxisSample {
    float       value;              /* +0x0 -1 .. 1 */
    u32         ms;                 /* +0x4 */
} InputAxisSample;

/* a control axis bound to a device axis (0x3c B; ControlInterface.cpp's
   ControlAxis_*) */
typedef struct InputAxisBinding {
    struct InputDevice *device;     /* +0x00 */
    void       *owner;              /* +0x04 Unbind's key */
    s32         axis;               /* +0x08 0 .. 5 */
    s32         lowCode;            /* +0x0c the action code of the axis's low end */
    s32         highCode;           /* +0x10 and of its high end */
    s32         field_14;           /* +0x14 */
    s32         field_18;           /* +0x18 */
    float       field_1c;           /* +0x1c BindAxis's */
    float       field_20;           /* +0x20 */
    float       value;              /* +0x24 the axis's, scaled */
    float       center;             /* +0x28 */
    float       min;                /* +0x2c */
    float       max;                /* +0x30 */
    float       deadHigh;           /* +0x34 center + the dead zone */
    float       deadLow;            /* +0x38 center - it */
} InputAxisBinding;

/* InputDevice (vtable 0x452350 at +0x18, 0x1c B; typeinfo 0x41e8c0) */
typedef struct InputDevice {
    s32         type;               /* +0x00 0 */
    s32         buttonCount;        /* +0x04 */
    s32         kind;               /* +0x08 the ctor's: 2 a pad, 0 a keyboard */
    s32         deviceType;         /* +0x0c -1 */
    u8          caps;               /* +0x10 bits 0-5: the axes present */
    u8          pad11[3];
    InputButtonDef *defs;           /* +0x14 [buttonCount], freed by the dtor */
    void      **vptr;               /* +0x18 */
} InputDevice;

/* InputDevice vtable slots (byte offsets from its vptr; pure in it) */
#define INPUT_SLOT_UNBIND       0x08    /* 0 (void *owner) */
#define INPUT_SLOT_DTOR         0x0c    /* 1 (short flag) */
#define INPUT_SLOT_GET_BUTTON   0x10    /* 2 (button, modifiers, InputButton *out) */
#define INPUT_SLOT_GET_ACTION   0x14    /* 3 (action, modifiers, InputButton *out) */
#define INPUT_SLOT_HAS_PRESSURE 0x18    /* 4 (button) */

/* JoystickDevice (vtable 0x452390 at +0x18 : PSXDevice : InputDevice;
   0x6b8 B before PSXJoystickDevice's fields; typeinfo 0x41e9d8) */
typedef struct JoystickDevice {
    InputDevice base;               /* +0x000 kind 2 */
    InputAxisSample history[6][16]; /* +0x01c each axis's last 16 samples */
    s32         historyIndex;       /* +0x31c */
    InputButton buttons[32];        /* +0x320 */
    s32         player;             /* +0x620 the ctor's */
    float       axes[6];            /* +0x624 */
    ContainerList axisBindings[6];  /* +0x63c InputAxisBinding * per axis */
    u8          flags;              /* +0x6b4 bit 0: "JoyDirectionFlipped" (bits 1-2 the
                                       PS2 class's) */
    u8          pad6b5[3];
} JoystickDevice;

#define JOY_DIRECTION_FLIPPED   0x01

/* KeyboardDevice (vtable 0x452360 at +0x18 : PSXDevice : InputDevice;
   0x189c B before PSXKeyboardDevice's fields; typeinfo 0x41e9a8) */
typedef struct KeyboardDevice {
    InputDevice base;               /* +0x0000 kind 0, 0x100 buttons */
    s32         connected;          /* +0x001c 1 */
    InputButton keys[0x100];        /* +0x0020 */
    ContainerList bindings[6];      /* +0x1820 */
    u32         modifiers;          /* +0x1898 the held modifier keys' bits */
} KeyboardDevice;

/* KeyboardDevice_CheckModifiers's values */
#define KEYMOD_ANY              0x3f
#define KEYMOD_EXACT            0x40    /* with the other bits: exactly those */
#define KEYMOD_OPTIONAL         0x80    /* (only with the game's option) */
#define KEYMOD_NONE             ((s32)0x80000000)

InputDevice *InputDevice_ctor(InputDevice *self, s32 kind);                     /* 0x00136760 */
InputDevice *InputDevice_dtor(InputDevice *self, short flag);                   /* 0x00136820 */
JoystickDevice *JoystickDevice_ctor(JoystickDevice *self, s32 player);          /* 0x001368a0 */
JoystickDevice *JoystickDevice_dtor(JoystickDevice *self, short flag);          /* 0x00136c20 */
int   JoystickDevice_GetButton(JoystickDevice *self, s32 button, s32 modifiers,
                               InputButton *out);                               /* 0x00136ca0 */
int   JoystickDevice_BindAxis(JoystickDevice *self, InputAxisBinding *binding, float a,
                              float b);                                         /* 0x00136db0 */
void  JoystickDevice_Unbind(JoystickDevice *self, void *owner);                 /* 0x00136eb0 */
void  JoystickDevice_SetAxis(JoystickDevice *self, s32 axis, float value, float max); /* 0x00136f60 */
int   JoystickDevice_GetAction(JoystickDevice *self, s32 action, s32 modifiers,
                               InputButton *out);                               /* 0x00137000 */
int   JoystickDevice_HasPressure(JoystickDevice *self, u32 button);              /* 0x001373f0 */
int   JoystickDevice_ActionHasPressure(JoystickDevice *self, s32 action);        /* 0x00137440 */
KeyboardDevice *KeyboardDevice_ctor(KeyboardDevice *self);                      /* 0x001374b0 */
void  KeyboardDevice_Unbind(KeyboardDevice *self, void *owner);                 /* 0x00137820 */
int   KeyboardDevice_CheckModifiers(KeyboardDevice *self, s32 modifiers);       /* 0x001378d0 */
KeyboardDevice *KeyboardDevice_dtor(KeyboardDevice *self, short flag);          /* 0x00137990 */
ContainerList *ContainerList_Binding_dtor(ContainerList *self, short flag);     /* 0x00136bc0 */

/* PSXJoystickDevice.cpp's PS2 device base */
InputDevice *PSXDevice_ctor(InputDevice *self, s32 kind);                       /* 0x00153a10 */
InputDevice *PSXDevice_dtor(InputDevice *self, short flag);                     /* 0x00153a50 */

#endif
