/* PSXInputDeviceType.cpp - curated reconstruction of TU
 * "PSXInputDeviceType.cpp" (0x153ca0-0x155fef, asserts at 0x41f590): the
 * PS2 input devices' work - PSXJoystickDevice (a pad through libpad: its
 * mode set up by Sony's sample state machine, read each frame into the
 * buttons and axes, the axes' history sampled, the two motors run) and
 * PSXKeyboardDevice (a USB keyboard through the IOP RPC client).
 * PSXJoystickDevice.cpp ends before it; the start-up code follows at
 * 0x155ff0. Their bases (JoystickDevice, KeyboardDevice) are in
 * InputDevice.cpp (curated/input_device.h); this TU keeps its own views.
 *
 * The pad's buttons are 16 definitions (a bit of the inverted button
 * word, or a pressure byte); MapButtons fills them for the pad's id
 * (digital 4, analog joystick 5, DualShock 7 with the pressure bytes,
 * NeGcon 2; the guns and mice are not taken).
 *
 * Checked against the disassembly.
 */
#include "curated/psx_control.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/input_device.h"       /* JoystickDevice_SetAxis, KeyboardDevice_* */
#include "curated/psx_render.h"         /* Mem_*, g_gameConfig */

extern int   DIntr(void);                                                       /* FUN_00362de0 */
extern int   EIntr(void);                                                       /* FUN_00362e28 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* FUN_0036cb20 */
extern void  __destroy_arr(void *array, void *dtor, u32 size, u32 count);      /* 0x0034d060 */
extern s32   IopRpc_Init(void);                                                 /* 0x001a8c20 */
extern s32   IopRpc_Call1(void *recv);                                          /* 0x001a8cc0 */
extern s32   IopRpc_Call2(u32 value, void *recv);                               /* 0x001a8d20 */
extern s32   IopRpc_Call3(u32 value, void *recv);                               /* 0x001a8d80 */
extern s32   IopRpc_Sync(s32 mode);                                             /* 0x001a8de0 */
extern int   scePadRead(int port, int slot, u8 *data);                          /* 0x003778d0 */
extern int   scePadGetState(int port, int slot);                                /* 0x00377950 */
extern int   scePadGetReqState(int port, int slot);                             /* 0x00377a68 */
extern int   scePadInfoAct(int port, int slot, int actno, int term);            /* 0x00377af0 */
extern int   scePadInfoMode(int port, int slot, int term, int offs);            /* 0x00377d30 */
extern int   scePadSetMainMode(int port, int slot, int offs, int lock);         /* 0x00377e68 */
extern int   scePadSetActDirect(int port, int slot, const u8 *data);            /* 0x00377f20 */
extern int   scePadSetActAlign(int port, int slot, const u8 *data);             /* 0x00377fe0 */
extern int   scePadInfoPressMode(int port, int slot);                           /* 0x00378220 */
extern int   scePadEnterPressMode(int port, int slot);                          /* 0x00378280 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */

static const char kFile[] = "PSXInputDeviceType.cpp";

#define PSXKEYBOARD_VTABLE      (PSXKeyboardDevice_vtable)
#define KEYBOARD_VTABLE         (KeyboardDevice_vtable)
#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define GAME_CONTROL()          (*(ControlInterface **)((u8 *)g_gameConfig + 4))
#define GAME_VIBRATION()        BIT_OF(*((u8 *)g_gameConfig + 0x22d), 0, 1)

/* libpad's states, request states, modes */
#define PAD_STATE_DISCONN       0
#define PAD_STATE_FINDPAD       1
#define PAD_STATE_FINDCTP1      2
#define PAD_STATE_EXECCMD       5
#define PAD_STATE_STABLE        6
#define PAD_STATE_ERROR         7
#define PAD_RSTAT_COMPLETE      0
#define PAD_RSTAT_FAILED        1

/* the set-up's phases */
#define PHASE_START             0
#define PHASE_ANALOG            40      /* 41, 42: the analog mode set and waited for */
#define PHASE_PRESSURE          70      /* 76, 77: the pressure mode */
#define PHASE_ACTUATORS         78
#define PHASE_DONE              99
#define PHASE_READY             100

/* a button's definition (12 B): a bit of the inverted button word, or a
   pressure byte of the pad's data */
typedef struct PadButtonDef {
    u8          flags;              /* +0x0 PBD_* */
    u8          pad1[3];
    s32         dataIndex;          /* +0x4 the pressure byte */
    u16         mask;               /* +0x8 */
    u8          padA[2];
} PadButtonDef;

#define PBD_PRESENT             0x01
#define PBD_PRESSURE            0x02

/* a button's state (0x18 B) */
typedef struct PadButton {
    s32         down;               /* +0x00 */
    float       value;              /* +0x04 0 .. 1 */
    s32         field_8;            /* +0x08 cleared at a release */
    s32         field_c;            /* +0x0c cleared at a press */
    s32         field_10;           /* +0x10 cleared at a release */
    s32         field_14;           /* +0x14 cleared at a press */
} PadButton;

/* an axis sample (8 B) */
typedef struct AxisSample {
    float       value;              /* +0x0 -1 .. 1 */
    u32         ms;                 /* +0x4 */
} AxisSample;

/* the PSXJoystickDevice (0x71c B) as this TU sees it */
typedef struct PSXJoystick {
    s32         type;               /* +0x000 MapButtons's: 1 NeGcon, 4 */
    s32         buttonCount;        /* +0x004 16 */
    u8          pad8[4];
    s32         deviceType;         /* +0x00c SetTypeFromId's */
    u8          caps;               /* +0x010 bits 0-5: what the pad has */
    u8          pad11[3];
    PadButtonDef *defs;             /* +0x014 [buttonCount] */
    void      **vptr;               /* +0x018 */
    AxisSample  history[6][16];     /* +0x01c each axis's last 16 samples */
    s32         historyIndex;       /* +0x31c */
    PadButton   buttons[32];        /* +0x320 */
    s32         player;             /* +0x620 its events' device */
    float       axes[6];            /* +0x624 0 .. 255 (127 centred) */
    u8          pad63c[0x78];
    u8          flags6b4;           /* +0x6b4 bits 1-2: the motors (3 when aligned) */
    u8          pad6b5[3];
    s32         port;               /* +0x6b8 */
    s32         slot;               /* +0x6bc */
    s32         ready;              /* +0x6c0 set up */
    s32         field_6c4;          /* +0x6c4 MapButtons's */
    float       motorTime[2];       /* +0x6c8 0: the big motor's (strength), 1: the small's */
    float       strength;           /* +0x6d0 200 */
    s32         lost;               /* +0x6d4 */
    s32         motorOn[2];         /* +0x6d8 */
    s32         phase;              /* +0x6e0 PHASE_* */
    s32         padId;              /* +0x6e4 scePadInfoMode's */
    s32         extId;              /* +0x6e8 */
    s32         id;                 /* +0x6ec MapButtons's */
    s32         state;              /* +0x6f0 scePadGetState's */
    u8          pad6f4[4];
    s32         axisData[6];        /* +0x6f8 the data byte of each axis (0: none) */
    u8          act[6];             /* +0x710 scePadSetActDirect's: [0] small on, [1] big */
    u8          align[6];           /* +0x716 scePadSetActAlign's */
} PSXJoystick;

/* bits 1-2 of flags6b4 are a 2-bit field (dsll32/dsrl32 reads) */
typedef struct JoyFlagBits {
    u8  dir : 1; u8  act : 2; u8  rest : 5;
} JoyFlagBits;
#define JOY_ACT(j)              (((JoyFlagBits *)&(j)->flags6b4)->act)
#define JOY_ACT_FIELD(j)        JOY_ACT(j)
#define JOY_SET_ACT_FIELD(j, v) (JOY_ACT(j) = (v))
#define JOY_SLOT_CONNECTED      0x50    /* the base's */

/* a key's state (0x18 B) */
typedef struct KeyState {
    s32         state;              /* +0x00 */
    s32         field_4;
    s32         field_8;            /* +0x08 */
    s32         field_c;
    s32         field_10;
    s32         field_14;
} KeyState;

/* the PSXKeyboardDevice (0x18a8 B) */
typedef struct PSXKeyboard {
    u8          pad0[8];
    s32         kind;               /* +0x0008 its events' kind */
    u8          padc[0xc];
    void      **vptr;               /* +0x0018 */
    s32         connected;          /* +0x001c */
    KeyState    keys[0x100];        /* +0x0020 */
    u8          bindings[6][0x14];  /* +0x1820 */
    u32         modifiers;          /* +0x1898 */
    u8         *info;               /* +0x189c the RPC's call 1: [1] keyboards, [2..] their slots */
    u8          pad18a0[4];
    u8         *data;               /* +0x18a4 call 2's: [1] valid, [2] modifiers, [4..6] keys */
} PSXKeyboard;

static u8 s_keyReport[12];                      /* 0x00486f10 the last report: 8 modifiers, 4 keys */

int   PSXJoystickDevice_MapButtons(PSXJoystick *self, s32 id);
void  PSXKeyboardDevice_Modifiers(PSXKeyboard *self);

/* 0x00153ca0 (228 B) the pad on port's slot; 16 button definitions */
s32 PSXJoystickDevice_Init(PSXInputDevice *dev, s32 port, s32 slot)
{
    PSXJoystick *self = (PSXJoystick *)dev;
    s32 i;

    self->port = port;
    self->slot = slot;
    self->buttonCount = 16;
    self->defs = (PadButtonDef *)Mem_AllocTemp(self->buttonCount * sizeof(PadButtonDef), kFile, 82);
    for (i = 0; i < self->buttonCount; i++) {
        self->defs[i].flags = 0;
        self->defs[i].dataIndex = 0;
        self->defs[i].mask = 0;
    }
    self->act[0] = 0;
    self->act[1] = 0;
    self->act[2] = 0;
    self->act[3] = 0;
    self->act[4] = 0;
    self->act[5] = 0;
    self->motorTime[0] = 0.0f;
    self->motorTime[1] = 0.0f;
    self->phase = PHASE_START;
    self->padId = 0;
    self->extId = 0;
    self->motorOn[0] = 0;
    self->motorOn[1] = 0;
    self->strength = 200.0f;
    self->lost = 0;
    return 1;
}

/* 0x00153d90 (8 B) vtable slot 20: the set-up again */
int PSXJoystickDevice_Restart(PSXJoystick *self)
{
    self->phase = PHASE_START;
    return 1;
}

/* 0x00153da0 (1232 B) vtable slot 22: the pad read - its axes (centred
   when it is not there), its buttons (a press or a release told to the
   controls), and its motors run out */
int PSXJoystickDevice_Update(PSXJoystick *self, float dt)
{
    s32 prev[32];
    u8 data[32];
    u16 raw;
    u32 bits;
    s32 i, v;
    s32 k;
    PadButtonDef *def;

    if (!VIRTUAL_CALL(self, vptr, JOY_SLOT_CONNECTED, int (*)(PSXJoystick *))(self))
        return 0;
    for (i = 0; i < self->buttonCount; i++) {
        prev[i] = self->buttons[i].down;
        self->buttons[i].down = 0;
        self->buttons[i].value = 0.0f;
    }
    if (scePadRead(self->port, self->slot, data) != 0 && data[0] == 0) {
        raw = ((data[2] << 8) | data[3]) ^ 0xffff;
    } else {
        for (i = 0; i < 6; i++)
            if (i == 2)
                JoystickDevice_SetAxis((JoystickDevice *)self, i, 128.0f,
                                   255.0f);
            else
                JoystickDevice_SetAxis((JoystickDevice *)self, i, 127.0f,
                                   255.0f);
        return 0;
    }
    bits = raw;
    for (i = 0; i < 6; i++) {
        if (self->axisData[i] != 0)
            self->axes[i] = (float)(u32)data[self->axisData[i]];
        else
            self->axes[i] = 127.0f;
        if (i == 2)
            JoystickDevice_SetAxis((JoystickDevice *)self, i, 255.0f - self->axes[2], 255.0f);
        else
            JoystickDevice_SetAxis((JoystickDevice *)self, i, self->axes[i], 255.0f);
    }
    for (i = 0; i < self->buttonCount; i++) {
        if (self->defs[i].flags & PBD_PRESSURE) {
            v = data[self->defs[i].dataIndex];
            if (v > 0x19) {
                self->buttons[i].value = 0.00390625f * (float)(v + 1);
                self->buttons[i].down = 1;
            }
        } else if (bits & self->defs[i].mask) {
            self->buttons[i].down = 1;
            self->buttons[i].value = 1.0f;
        } else {
            self->buttons[i].value = 0.0f;
        }
    }
    for (i = 0; i < self->buttonCount; i++) {
        if (self->buttons[i].down == prev[i])
            continue;
        if (!self->buttons[i].down) {
            self->buttons[i].field_10 = 0;
            self->buttons[i].field_8 = 0;
            ControlInterface_QueueEvent(GAME_CONTROL(), i, 2, 0, self->player);
        } else {
            self->buttons[i].field_14 = 0;
            self->buttons[i].field_c = 0;
            ControlInterface_QueueEvent(GAME_CONTROL(), i, 2, 1, self->player);
        }
    }
    if (!(self->state != PAD_STATE_STABLE)) {

        /* the big motor: strength for motorTime[0] */
        if (self->motorOn[0]) {
            self->motorTime[0] = self->motorTime[0] - dt;
            if (self->motorTime[0] <= 0.0f) {
                self->act[1] = 0;
                scePadSetActDirect(self->port, self->slot, self->act);
                self->motorOn[0] = 0;
                self->motorTime[0] = 0.0f;
            }
        } else if (!(self->motorTime[0] <= 0.0f)) {
            self->act[1] = (u8)(u32)self->strength;
            scePadSetActDirect(self->port, self->slot, self->act);
            self->motorOn[0] = 1;
        }
        /* the small motor: on for motorTime[1] */
        if (self->motorOn[1]) {
            self->motorTime[1] = self->motorTime[1] - dt;
            if (self->motorTime[1] <= 0.0f) {
                self->act[0] = 0;
                scePadSetActDirect(self->port, self->slot, self->act);
                self->motorOn[1] = 0;
                self->motorTime[1] = 0.0f;
            }
        } else if (!(self->motorTime[1] <= 0.0f)) {
            self->act[0] = 1;
            scePadSetActDirect(self->port, self->slot, self->act);
            self->motorOn[1] = 1;
        }
    }
    return 1;
}

/* the time in ms from timer 0's overflows and count (inlined) */
static inline u32 Timer_Ms(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (u32)((float)(n * 57600 + c) * 0.0017361111f);
}

/* 0x00154270 (1344 B) vtable slot 21: a sample of the axes into their
   history (centred until set up); axis 1's taken from the d-pad's up and
   down when they are pressed */
void PSXJoystickDevice_Sample(PSXJoystick *self)
{
    u8 data[32];
    PadButton unused[32];
    u32 ms, bits;
    u16 raw;
    s32 a, i;

    ms = Timer_Ms();
    if (!self->ready) {
        for (a = 0; a < 6; a++) {
            self->axes[a] = 127.0f;
            self->history[a][self->historyIndex].value = -1.0f + 2.0f * (self->axes[a] / 255.0f);
            self->history[a][self->historyIndex].ms = ms;
        }
        self->history[1][self->historyIndex].value = -1.0f;
        self->historyIndex++;
        if (!(self->historyIndex < 16))
            self->historyIndex = 0;
        return;
    }
    if (scePadRead(self->port, self->slot, data) > 0) {
        raw = ((data[2] << 8) | data[3]) ^ 0xffff;
    } else {
        for (a = 0; a < 6; a++)
            if (a == 2)
                JoystickDevice_SetAxis((JoystickDevice *)self, a, 128.0f,
                                   255.0f);
            else
                JoystickDevice_SetAxis((JoystickDevice *)self, a, 127.0f,
                                   255.0f);
        return;
    }
    bits = raw;
    for (a = 0; a < 32; a++) {
        unused[a].down = 0;
        unused[a].value = 0.0f;
    }
    for (a = 0; a < 6; a++) {
        if (self->axisData[a] != 0)
            self->axes[a] = (float)(u32)data[self->axisData[a]];
        else
            self->axes[a] = 127.0f;
        self->history[a][self->historyIndex].value = -1.0f + 2.0f * (self->axes[a] / 255.0f);
        self->history[a][self->historyIndex].ms = ms;
    }
    if (self->defs[a].flags & PBD_PRESSURE) {
        if (data[self->defs[14].dataIndex])
            self->history[1][self->historyIndex].value = 1.0f;
        if (data[self->defs[12].dataIndex])
            self->history[1][self->historyIndex].value = -1.0f;
    } else {
        if (bits & self->defs[14].mask)
            self->history[1][self->historyIndex].value = 1.0f;
        if (bits & self->defs[12].mask)
            self->history[1][self->historyIndex].value = -1.0f;
    }
    self->historyIndex++;
    if (!(self->historyIndex < 16))
        self->historyIndex = 0;
}

/* 0x001547b0 (152 B) vtable slot 23: the device type for the pad's id */
void PSXJoystickDevice_SetTypeFromId(PSXJoystick *self)
{
    switch (self->id) {
    case 4:
        self->deviceType = 4;
        break;
    case 7:
        self->deviceType = 10;
        break;
    case 2:
        self->deviceType = 6;
        break;
    case 5:
        self->deviceType = 3;
        break;
    case 3:
    case 6:
        self->deviceType = 8;
        break;
    case 0x100:
    case 0x300:
        self->deviceType = 9;
        break;
    default:
        self->deviceType = 4;
        break;
    }
}

/* 0x00154850 (16 B) vtable slot 6 */
int PSXJoystickDevice_Slot6(PSXJoystick *self, s32 a, float *out)
{
    *out = -1.0f;
    return 1;
}

/* 0x00154860 (16 B) vtable slot 7 */
int PSXJoystickDevice_Slot7(PSXJoystick *self, s32 a, s32 *out)
{
    *out = 0;
    *out = 0;
    return 0;
}

/* 0x00154870 (8 B) vtable slot 8 */
int PSXJoystickDevice_Slot8(PSXJoystick *self)
{
    return 0;
}

/* 0x00154880 (8 B) vtable slot 9 */
int PSXJoystickDevice_Slot9(PSXJoystick *self)
{
    return 0;
}

/* 0x00154890 (8 B) vtable slot 10 */
int PSXJoystickDevice_Slot10(PSXJoystick *self)
{
    return 0;
}

/* 0x001548a0 (8 B) vtable slot 11 */
int PSXJoystickDevice_Slot11(PSXJoystick *self)
{
    return 0;
}

/* 0x001548b0 (8 B) vtable slot 12 */
int PSXJoystickDevice_Slot12(PSXJoystick *self)
{
    return 0;
}

/* 0x001548c0 (8 B) vtable slot 13 */
int PSXJoystickDevice_Slot13(PSXJoystick *self)
{
    return 0;
}

/* 0x001548d0 (36 B) vtable slot 14: a motor stopped */
int PSXJoystickDevice_StopMotor(PSXJoystick *self, s32 motor)
{
    if (motor == 0)
        self->motorTime[0] = 0.0f;
    else if (motor == 1)
        self->motorTime[1] = 0.0f;
    return 0;
}

/* 0x00154900 (288 B) vtable slot 15: motor run for time (0 .. 5 s;
   motor 0 at strength 0 .. 255), with the vibration on and the motors
   aligned */
int PSXJoystickDevice_Rumble(PSXJoystick *self, s32 motor, s32 strength, float time)
{
    if (!GAME_VIBRATION())
        return 1;
    if (JOY_ACT_FIELD(self) != 3)
        return 0;
    switch (motor) {
    case 0:
        self->motorTime[0] = FMIN(FMAX(time, 0.0f), 5.0f);
        strength = (strength > 0) ? strength : 0;
        strength = (strength < 0xff) ? strength : 0xff;
        self->strength = (float)strength;
        break;
    case 1:
        self->motorTime[1] = FMIN(FMAX(time, 0.0f), 5.0f);
        break;
    }
    return 1;
}

/* 0x00154a20 (1312 B) vtable slot 18: one step of the pad's set-up (the
   analog mode locked, the pressure mode, the motors aligned); 1 when
   set up and not lost */
int PSXJoystickDevice_Setup(PSXJoystick *self)
{
    s32 i, n;

    self->lost = 0;
    switch (self->state) {
    case PAD_STATE_DISCONN:
        self->phase = PHASE_START;
        self->ready = 0;
        return 0;
    case PAD_STATE_FINDPAD:
    case PAD_STATE_ERROR:
        self->phase = PHASE_START;
        self->lost = 1;
        return 0;
    case PAD_STATE_EXECCMD:
        return 0;
    case PAD_STATE_STABLE:
        if (self->phase == PHASE_READY) {
            self->padId = scePadInfoMode(self->port, self->slot, 1, 0);
            if (self->padId == 4)
                self->phase = PHASE_START;
            else
                return 1;
        }
        break;
    case PAD_STATE_FINDCTP1:
        if (self->phase == PHASE_READY)
            return 1;
        break;
    default:
        if (self->ready && !self->lost) {
            self->ready = 0;
            self->phase = PHASE_START;
            self->lost = 1;
            return 0;
        }
        break;
    }

    switch (self->phase) {
    case PHASE_START:
        if (self->state == PAD_STATE_STABLE) {
            self->ready = 1;
            self->padId = scePadInfoMode(self->port, self->slot, 1, 0);
            if (self->padId == 0)
                break;
            self->extId = scePadInfoMode(self->port, self->slot, 2, 0);
            if (self->extId > 0)
                self->padId = self->extId;
            if (self->padId == 4 || self->padId == 7)
                self->phase = PHASE_ANALOG;
            else
                self->phase = PHASE_DONE;
        } else if (self->state == PAD_STATE_FINDCTP1) {
            self->padId = 4;
            self->ready = 1;
            PSXJoystickDevice_MapButtons(self, self->padId);
            self->phase = PHASE_READY;
        }
        break;
    case PHASE_ANALOG:
        if (scePadInfoMode(self->port, self->slot, 4, -1) == 0) {
            self->phase = PHASE_DONE;
            break;
        }
        self->phase++;
        /* fall through */
    case PHASE_ANALOG + 1:
        if (scePadSetMainMode(self->port, self->slot, 1, 3) == 1)
            self->phase++;
        break;
    case PHASE_ANALOG + 2:
        if (scePadGetReqState(self->port, self->slot) == PAD_RSTAT_FAILED)
            self->phase--;
        if (scePadGetReqState(self->port, self->slot) == PAD_RSTAT_COMPLETE &&
            self->state == PAD_STATE_STABLE) {
            self->padId = scePadInfoMode(self->port, self->slot, 1, 0);
            if (self->padId != 0) {
                self->extId = scePadInfoMode(self->port, self->slot, 2, 0);
                if (self->extId > 0)
                    self->padId = self->extId;
                PSXJoystickDevice_MapButtons(self, self->padId);
                self->phase = PHASE_PRESSURE;
            }
        }
        break;
    case PHASE_PRESSURE:
        if (scePadInfoPressMode(self->port, self->slot) == 1) {
            self->phase = 76;
            break;
        }
        for (i = 0; i < self->buttonCount; i++) {
            *(s8 *)&self->defs[i].flags = (*(s8 *)&self->defs[i].flags | PBD_PRESSURE) ^ PBD_PRESSURE;
            self->defs[i].dataIndex = 0;
        }
        self->phase = PHASE_ACTUATORS;
        break;
    case 76:
        if (scePadEnterPressMode(self->port, self->slot) == 1)
            self->phase++;
        break;
    case 77:
        if (scePadGetReqState(self->port, self->slot) == PAD_RSTAT_FAILED)
            self->phase--;
        if (scePadGetReqState(self->port, self->slot) == PAD_RSTAT_COMPLETE)
            self->phase++;
        break;
    case PHASE_ACTUATORS:
        n = scePadInfoAct(self->port, self->slot, -1, 0);
        if (n != 0 && n == 2) {
            JOY_ACT(self) |= 1;
            self->align[0] = 0;
            self->align[1] = 1;
            self->align[2] = 0xff;
            self->align[3] = 0xff;
            self->align[4] = 0xff;
            self->align[5] = 0xff;
            if (scePadSetActAlign(self->port, self->slot, self->align) == 0)
                JOY_ACT(self) &= 0xfe;
        }
        self->phase = PHASE_DONE;
        break;
    case PHASE_DONE:
        self->ready = (u8)!(self->state == PAD_STATE_DISCONN);
        self->phase++;
        break;
    default:
        break;
    }
    if (self->lost || !self->ready)
        return 0;
    return 1;
}

/* the definitions' masks for the 14 digital buttons (inlined into each
   pad's case) */
static inline void SetMasks(PSXJoystick *self)
{
    self->defs[0].mask = 0x10;                                       /* triangle */
    self->defs[1].mask = 0x20;                                       /* circle */
    self->defs[2].mask = 0x40;                                       /* cross */
    self->defs[3].mask = 0x80;                                       /* square */
    self->defs[6].mask = 0x1;                                        /* L2 */
    self->defs[7].mask = 0x2;                                        /* R2 */
    self->defs[5].mask = 0x8;                                        /* R1 */
    self->defs[4].mask = 0x4;                                        /* L1 */
    self->defs[8].mask = 0x100;                                      /* select */
    self->defs[9].mask = 0x800;                                      /* start */
}

/* the d-pad's (inlined) */
static inline void SetDpadMasks(PSXJoystick *self)
{
    self->defs[12].mask = 0x1000;                                    /* up */
    self->defs[13].mask = 0x2000;                                    /* right */
    self->defs[14].mask = 0x4000;                                    /* down */
    self->defs[15].mask = 0x8000;                                    /* left */
}

/* 0x00154f40 (2320 B) the buttons and axes for the pad's id; 0 for a pad
   not taken */
int PSXJoystickDevice_MapButtons(PSXJoystick *self, s32 id)
{
    s32 i;
    s32 ok = 1;

    self->id = id;
    self->type = 0;
    BIT_OF(self->caps, 0, 0) = 0;
    BIT_OF(self->caps, 0, 1) = 0;
    BIT_OF(self->caps, 0, 2) = 0;
    BIT_OF(self->caps, 0, 3) = 0;
    BIT_OF(self->caps, 0, 4) = 0;
    BIT_OF(self->caps, 0, 5) = 0;
    self->field_6c4 = 0;
    for (i = 0; i < 6; i++)
        self->axisData[i] = 0;
    for (i = 0; i < self->buttonCount; i++) {
        self->defs[i].flags = 0;
        self->defs[i].dataIndex = 0;
        self->defs[i].mask = 0;
    }
    switch (id) {
    case 4:                                                 /* digital */
        self->type = 0;
        BIT_OF(self->caps, 0, 0) = 0;
        BIT_OF(self->caps, 0, 1) = 0;
        BIT_OF(self->caps, 0, 2) = 0;
        BIT_OF(self->caps, 0, 3) = 0;
        BIT_OF(self->caps, 0, 4) = 0;
        BIT_OF(self->caps, 0, 5) = 0;
        self->field_6c4 = 0;
        SetMasks(self);
        SetDpadMasks(self);
        self->defs[0].flags = PBD_PRESENT;
        self->defs[1].flags = PBD_PRESENT;
        self->defs[2].flags = PBD_PRESENT;
        self->defs[3].flags = PBD_PRESENT;
        self->defs[6].flags = PBD_PRESENT;
        self->defs[7].flags = PBD_PRESENT;
        self->defs[5].flags = PBD_PRESENT;
        self->defs[4].flags = PBD_PRESENT;
        self->defs[8].flags = PBD_PRESENT;
        self->defs[9].flags = PBD_PRESENT;
        self->defs[12].flags = PBD_PRESENT;
        self->defs[13].flags = PBD_PRESENT;
        self->defs[14].flags = PBD_PRESENT;
        self->defs[15].flags = PBD_PRESENT;
        break;
    case 7:                                                 /* DualShock 2 */
        self->type = 4;
        BIT_OF(self->caps, 0, 0) = 1;
        BIT_OF(self->caps, 0, 1) = 1;
        BIT_OF(self->caps, 0, 2) = 1;
        BIT_OF(self->caps, 0, 3) = 0;
        BIT_OF(self->caps, 0, 4) = 0;
        BIT_OF(self->caps, 0, 5) = 1;
        self->field_6c4 = 2;
        self->defs[0].dataIndex = 0xc;
        self->defs[1].dataIndex = 0xd;
        self->defs[2].dataIndex = 0xe;
        self->defs[3].dataIndex = 0xf;
        self->defs[6].dataIndex = 0x12;
        self->defs[7].dataIndex = 0x13;
        self->defs[4].dataIndex = 0x10;
        self->defs[5].dataIndex = 0x11;
        self->defs[12].dataIndex = 0xa;
        self->defs[13].dataIndex = 0x8;
        self->defs[14].dataIndex = 0xb;
        self->defs[15].dataIndex = 0x9;
        SetMasks(self);
        self->defs[10].mask = 0x400;                                 /* R3 */
        self->defs[11].mask = 0x200;                                 /* L3 */
        SetDpadMasks(self);
        self->defs[0].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[1].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[2].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[3].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[6].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[7].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[5].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[4].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[8].flags = PBD_PRESENT;
        self->defs[9].flags = PBD_PRESENT;
        self->defs[10].flags = PBD_PRESENT;
        self->defs[11].flags = PBD_PRESENT;
        self->defs[12].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[13].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[14].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[15].flags = PBD_PRESENT | PBD_PRESSURE;
        self->axisData[0] = 6;
        self->axisData[1] = 7;
        self->axisData[2] = 4;
        self->axisData[5] = 5;
        break;
    case 2:                                                 /* NeGcon */
        self->type = 1;
        BIT_OF(self->caps, 0, 0) = 1;
        BIT_OF(self->caps, 0, 1) = 0;
        BIT_OF(self->caps, 0, 2) = 0;
        BIT_OF(self->caps, 0, 3) = 0;
        BIT_OF(self->caps, 0, 4) = 0;
        BIT_OF(self->caps, 0, 5) = 0;
        self->field_6c4 = 1;
        self->defs[3].dataIndex = 6;
        self->defs[2].dataIndex = 5;
        self->defs[4].dataIndex = 7;
        self->defs[0].mask = 0x10;
        self->defs[1].mask = 0x20;
        self->defs[5].mask = 0x8;
        self->defs[9].mask = 0x800;
        SetDpadMasks(self);
        self->defs[0].flags = PBD_PRESENT;
        self->defs[1].flags = PBD_PRESENT;
        self->defs[2].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[3].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[5].flags = PBD_PRESENT;
        self->defs[4].flags = PBD_PRESENT | PBD_PRESSURE;
        self->defs[9].flags = PBD_PRESENT;
        self->defs[12].flags = PBD_PRESENT;
        self->defs[13].flags = PBD_PRESENT;
        self->defs[14].flags = PBD_PRESENT;
        self->defs[15].flags = PBD_PRESENT;
        self->axisData[0] = 4;
        break;
    case 5:                                                 /* analog joystick */
        self->type = 4;
        BIT_OF(self->caps, 0, 0) = 1;
        BIT_OF(self->caps, 0, 1) = 1;
        BIT_OF(self->caps, 0, 2) = 1;
        BIT_OF(self->caps, 0, 3) = 0;
        BIT_OF(self->caps, 0, 4) = 0;
        BIT_OF(self->caps, 0, 5) = 1;
        self->field_6c4 = 0;
        SetMasks(self);
        SetDpadMasks(self);
        self->defs[0].flags = PBD_PRESENT;
        self->defs[1].flags = PBD_PRESENT;
        self->defs[2].flags = PBD_PRESENT;
        self->defs[3].flags = PBD_PRESENT;
        self->defs[6].flags = PBD_PRESENT;
        self->defs[7].flags = PBD_PRESENT;
        self->defs[5].flags = PBD_PRESENT;
        self->defs[4].flags = PBD_PRESENT;
        self->defs[8].flags = PBD_PRESENT;
        self->defs[9].flags = PBD_PRESENT;
        self->defs[12].flags = PBD_PRESENT;
        self->defs[13].flags = PBD_PRESENT;
        self->defs[14].flags = PBD_PRESENT;
        self->defs[15].flags = PBD_PRESENT;
        self->axisData[0] = 6;
        self->axisData[1] = 7;
        self->axisData[2] = 4;
        self->axisData[5] = 5;
        break;
    case 3:
    case 6:
    case 0x100:
    case 0x300:
    default:
        ok = 0;
        break;
    }
    return ok;
}

/* 0x00155850 (64 B) */
PSXKeyboard *PSXKeyboardDevice_ctor(PSXKeyboard *self)
{
    KeyboardDevice_ctor((KeyboardDevice *)self);
    self->vptr = PSXKEYBOARD_VTABLE;
    self->info = NULL;
    self->data = NULL;
    self->connected = 0;
    return self;
}

/* 0x00155890 (192 B) vtable slot 1 (the base's dtor inlined) */
PSXKeyboard *PSXKeyboardDevice_dtor(PSXKeyboard *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXKEYBOARD_VTABLE;
        if (self->data != NULL)
            Mem_Free(self->data, kFile, 1007);
        if (self->info != NULL)
            Mem_Free(self->info, kFile, 1010);
        if (self != NULL) {
            self->vptr = KEYBOARD_VTABLE;
            __destroy_arr(self->bindings, (void *)ContainerList_Binding_dtor, 0x14, 6);
            PSXDevice_dtor((InputDevice *)self, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00155950 (160 B) vtable slot 2: the RPC's buffers and binding; a
   keyboard there? */
int PSXKeyboardDevice_Init(PSXKeyboard *self)
{
    self->info = (u8 *)Mem_AllocAligned(0x40, 0x80, kFile, 1019);
    self->data = (u8 *)Mem_AllocAligned(0x40, 0x80, kFile, 1020);
    IopRpc_Init();
    IopRpc_Call1(self->info);
    IopRpc_Sync(0);
    if (!(self->info[2] != 0 || self->info[3] != 0))
        self->connected = 0;
    else
        self->connected = 1;
    return 1;
}

/* 0x001559f0 (8 B) vtable slot 3 */
void PSXKeyboardDevice_Slot3(PSXKeyboard *self)
{
}

/* 0x00155a00 (8 B) vtable slot 6 */
int PSXKeyboardDevice_Slot6(PSXKeyboard *self)
{
    return 0;
}

/* 0x00155a10 (160 B) vtable slot 4: key's state (into out when given) */
int PSXKeyboardDevice_GetKey(PSXKeyboard *self, s32 key, s32 a, s32 *out)
{
    if (!KeyboardDevice_CheckModifiers((KeyboardDevice *)self, a))
        return 0;
    if (self->keys[key].state == 1) {
        if (out != NULL) {
            out[0] = ((__typeof__(self->keys[0]) *)self->keys)[key].state;
            out[2] = self->keys[key].field_8;
            out[3] = self->keys[key].field_c;
            out[4] = self->keys[key].field_10;
            out[5] = self->keys[key].field_14;
        }
        return 1;
    }
    return 0;
}

/* a key pressed or released: told to the controls (inlined) */
static inline void KeyEvent(PSXKeyboard *self, u8 key, s32 down)
{
    ControlInterface_QueueEvent(GAME_CONTROL(), key, self->kind, down, 0);
}

/* 0x00155ab0 (1088 B) vtable slot 5: the first keyboard's report read
   through the RPC; its modifiers (as keys 0x70-0x77) and up to three keys
   compared with the last report, each change told to the controls */
int PSXKeyboardDevice_Poll(PSXKeyboard *self)
{
    static s32 s_unused = 0;                    /* 0x00486f20, guarded */
    u8 report[12];
    u8 reply[0x80];
    s32 mods, k;
    s32 n, i;

    (void)s_unused;
    if (IopRpc_Call1(self->info) != 0) {
        self->connected = 0;
        return 0;
    }
    IopRpc_Sync(0);
    if (self->info[1] == 0) {
        self->connected = 0;
        return 0;
    }
    self->connected = 1;
    for (n = 0; self->info[2 + n] == 0; n++)
        ;
    PSXKeyboardDevice_Modifiers(self);
    if (IopRpc_Call2(n, self->data) != 0)
        return 0;
    IopRpc_Sync(0);
    if (IopRpc_Call3(n, reply) != 0)
        return 0;
    IopRpc_Sync(0);
    if (self->data[1] == 0)
        return 0;

    memset(report, 0, 12);
    mods = self->data[2];
    if (mods & 0x01)
        report[0] = 0x72;
    if (self->data[2] & 0x02)
        report[1] = 0x76;
    if (self->data[2] & 0x04)
        report[2] = 0x70;
    if (self->data[2] & 0x08)
        report[3] = 0x74;
    if (self->data[2] & 0x10)
        report[4] = 0x73;
    if (self->data[2] & 0x20)
        report[5] = 0x77;
    if (self->data[2] & 0x40)
        report[6] = 0x71;
    if (self->data[2] & 0x80)
        report[7] = 0x75;
    for (i = 4; i < 7; i++) {
        if (self->data[i] != 0)
            report[i + 4] = self->data[i];
    }

    for (i = 0; i < 8; i++) {
        if (report[i] != s_keyReport[i]) {
            if (s_keyReport[i] != 0) {
                self->keys[s_keyReport[i]].state = 0;
                KeyEvent(self, s_keyReport[i], 0);
            }
            k = report[i];
            if (k != 0) {
                KeyEvent(self, (u8)k, 1);
                self->keys[report[i]].state = 1;
            }
        }
        s_keyReport[i] = report[i];
    }
    for (i = 8; i < 12; i++) {
        k = s_keyReport[i];
        if (k != report[8] && k != report[9] && k != report[10] && k != report[11] && k != 0) {
            self->keys[(u8)k].state = 0;
            KeyEvent(self, s_keyReport[i], 0);
        }
        k = report[i];
        if (k != s_keyReport[8] && k != s_keyReport[9] && k != s_keyReport[10] &&
            k != s_keyReport[11] && k != 0) {
            KeyEvent(self, k, 1);
            self->keys[report[i]].state = 1;
        }
    }
    s_keyReport[8] = report[8];
    s_keyReport[9] = report[9];
    s_keyReport[10] = report[10];
    s_keyReport[11] = report[11];
    PSXKeyboardDevice_Modifiers(self);
    return 1;
}

/* 0x00155ef0 (208 B) the modifier bits from their keys' states */
void PSXKeyboardDevice_Modifiers(PSXKeyboard *self)
{
    self->modifiers = 0;
    if (self->keys[0x76].state == 1)
        self->modifiers |= 0x01;
    if (self->keys[0x77].state == 1)
        self->modifiers |= 0x02;
    if (self->keys[0x70].state == 1)
        self->modifiers |= 0x10;
    if (self->keys[0x71].state == 1)
        self->modifiers |= 0x20;
    if (self->keys[0x72].state == 1)
        self->modifiers |= 0x04;
    if (self->keys[0x73].state == 1)
        self->modifiers |= 0x08;
    if (self->keys[0x35].state == 1)
        self->modifiers |= 0x80;
}

/* 0x00155fc0 (8 B) the joystick's vtable slot 16: set up */
int PSXJoystickDevice_IsReady(PSXJoystick *self)
{
    return self->ready;
}

/* 0x00155fd0 (16 B) its vtable slot 17: the set-up finished */
int PSXJoystickDevice_IsSetUp(PSXJoystick *self)
{
    return self->phase == PHASE_READY;
}

/* 0x00155fe0 (8 B) its vtable slot 19 */
int PSXJoystickDevice_IsLost(PSXJoystick *self)
{
    return self->lost;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *InputDevice_typeinfo[2] = { "InputDevice", 0 };         /* 0x0041f5f8 */
static const void *PSXInputDevice_typeinfo_bases[] = {       /* 0x0041f610 */
    (void *)InputDevice_typeinfo, 0, 0, 0,
};
static const void *PSXInputDevice_typeinfo[2] = { "PSXInputDevice", PSXInputDevice_typeinfo_bases };      /* 0x0041f620 */
static const void *KeyboardDevice_typeinfo_bases[] = {       /* 0x0041f640 */
    (void *)InputDevice_typeinfo, 0, (void *)PSXInputDevice_typeinfo, 0, 0, 0,
};
static const void *KeyboardDevice_typeinfo[2] = { "KeyboardDevice", KeyboardDevice_typeinfo_bases };      /* 0x0041f658 */
static const void *PSXKeyboardDevice_typeinfo_bases[] = {    /* 0x0041f660 */
    (void *)InputDevice_typeinfo, 0, (void *)PSXInputDevice_typeinfo, 0, (void *)KeyboardDevice_typeinfo, 0, 0, 0,
};
static const void *PSXKeyboardDevice_typeinfo[2] = { "PSXKeyboardDevice", PSXKeyboardDevice_typeinfo_bases };   /* 0x0041f680 */
static const void *JoystickDevice_typeinfo_bases[] = {       /* 0x0041f6c0 */
    (void *)InputDevice_typeinfo, 0, (void *)PSXInputDevice_typeinfo, 0, 0, 0,
};
static const void *JoystickDevice_typeinfo[2] = { "JoystickDevice", JoystickDevice_typeinfo_bases };      /* 0x0041f6d8 */
static const void *PSXJoystickDevice_typeinfo_bases[] = {    /* 0x0041f6e0 */
    (void *)InputDevice_typeinfo, 0, (void *)PSXInputDevice_typeinfo, 0, (void *)JoystickDevice_typeinfo, 0, 0, 0,
};
static const void *PSXJoystickDevice_typeinfo[2] = { "PSXJoystickDevice", PSXJoystickDevice_typeinfo_bases };   /* 0x0041f700 */
PSXInputDevice * PSXJoystickDevice_dtor(struct PSXInputDevice *, short);
void *PSXKeyboardDevice_vtable[] = {          /* 0x00452bb0 */
    (void *)PSXKeyboardDevice_typeinfo, 0, (void *)KeyboardDevice_Unbind, (void *)PSXKeyboardDevice_dtor,
    (void *)PSXKeyboardDevice_Init, (void *)PSXKeyboardDevice_Slot3, (void *)PSXKeyboardDevice_GetKey,
    (void *)PSXKeyboardDevice_Poll, (void *)PSXKeyboardDevice_Slot6,
};
void *PSXJoystickDevice_vtable[] = {          /* 0x00452be0 */
    (void *)PSXJoystickDevice_typeinfo, 0, (void *)JoystickDevice_Unbind, (void *)PSXJoystickDevice_dtor,
    (void *)JoystickDevice_GetButton, (void *)JoystickDevice_GetAction, (void *)JoystickDevice_HasPressure,
    (void *)JoystickDevice_ActionHasPressure, (void *)PSXJoystickDevice_Slot6,
    (void *)PSXJoystickDevice_Slot7, (void *)PSXJoystickDevice_Slot8, (void *)PSXJoystickDevice_Slot9,
    (void *)PSXJoystickDevice_Slot10, (void *)PSXJoystickDevice_Slot11, (void *)PSXJoystickDevice_Slot12,
    (void *)PSXJoystickDevice_Slot13, (void *)PSXJoystickDevice_StopMotor, (void *)PSXJoystickDevice_Rumble,
    (void *)PSXJoystickDevice_IsReady, (void *)PSXJoystickDevice_IsSetUp, (void *)PSXJoystickDevice_Setup,
    (void *)PSXJoystickDevice_IsLost, (void *)PSXJoystickDevice_Restart, (void *)PSXJoystickDevice_Sample,
    (void *)PSXJoystickDevice_Update, (void *)PSXJoystickDevice_SetTypeFromId,
};
