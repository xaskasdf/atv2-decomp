/* ControlInterface.cpp - curated reconstruction of TU "ControlInterface.cpp"
 * (0x121c40-0x1231af, asserts at 0x41e170): ControlInterface (see
 * curated/psx_control.h; PSXControl is built on it), the action maps
 * (ControlMap), the axis bindings (ControlAxis_* on InputAxisBinding) and
 * the binding tests. CollisionObject.cpp ends before it (its last
 * functions are three this-adjusting thunks); Cube.cpp follows at
 * 0x1231b0.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#include "curated/psx_control.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* Mem_*, g_gameConfig */
#include <stdarg.h>

extern int   scePadRead(int port, int slot, u8 *data);                          /* 0x003778d0 */

static const char kFile[] = "ControlInterface.cpp";

#define CONTROLINTERFACE_VTABLE (ControlInterface_vtable)
#define GAME_CONTROL()          ((ControlInterface *)*(void **)((u8 *)g_gameConfig + 4))
#define GAME_VPTR()             (*(void ***)((u8 *)g_gameConfig + 0x284))
#define GAME_SLOT_KEY_DOWN      0x40    /* (game, event, button) */
#define GAME_SLOT_KEY_UP        0x44
#define DEV_CALL(d, slot, T)    VIRTUAL_CALL((d), vptr, (slot), T)
#define PAD_SLOT_HELD           0x10    /* (code, modifiers, out): a pad's button */
#define PAD_SLOT_PRESSED        0x14    /* (code, modifiers, out): its action */
#define KEYS_SLOT_HELD          0x18    /* the keyboard's */
#define KEYS_SLOT_PRESSED       0x20
#define OTHER_SLOT_HELD         0x18    /* the third device's */
#define OTHER_SLOT_PRESSED      0x1c
#define PAD_SLOT_EMPTY          0x4c    /* its queue drained */
#define PAD_SLOT_POP            0x50

/* a binding of an action (12 B) */
typedef struct ControlBinding {
    s32         code;               /* +0x0 */
    s32         kind;               /* +0x4 CONTROL_* */
    s32         player;             /* +0x8 */
} ControlBinding;

static s32 s_nextId;                            /* 0x00462e78 */

/* 0x00121c40 (112 B) the binding is (code, kind) (a keyboard one only
   with its modifiers held) */
int ControlBinding_Matches(s32 code, s32 kind, const ControlBinding *b, s32 modifiers)
{
    return b->code == code && b->kind == kind &&
           (kind != CONTROL_KEYBOARD ||
            (GAME_CONTROL()->inputs != NULL &&
             KeyboardDevice_CheckModifiers((KeyboardDevice *)GAME_CONTROL()->inputs, modifiers) != 0));
}

/* 0x00121cb0 (292 B) action is mapped to the binding's code (a keyboard
   one only with its modifiers held) */
int ControlBinding_IsMapped(s32 action, s32 kind, const ControlBinding *b, u32 modifiers)
{
    ControlInterface *ctl = GAME_CONTROL();
    s32 code;

    if (ctl->maps == NULL)
        return 0;
    switch (kind) {                     /* (tested 1, 0, 2: the last label first) */
    case 2:
        ControlMap_Lookup(GAME_CONTROL()->maps, action, &code, b->player);
        break;
    case CONTROL_KEYBOARD:
        if (ctl->inputs != NULL &&
            !KeyboardDevice_CheckModifiers((KeyboardDevice *)ctl->inputs, modifiers))
            return 0;
        ControlMap_KeyFor(GAME_CONTROL()->maps, action, &code);
        break;
    case 1:
        ControlMap_OtherFor(GAME_CONTROL()->maps, action, &code);
        break;
    default:
        code = -1;
        break;
    }
    return (u8)(b->code == code && b->kind == kind && code != -1);
}

/* ============================== the action maps */

/* 0x00121de0 (40 B) */
ControlMap *ControlMap_ctor(ControlMap *self)
{
    ControlMap_Clear(self);
    return self;
}

/* 0x00121e10 (80 B) every action unmapped */
void ControlMap_Clear(ControlMap *self)
{
    s32 i, k, v;

    for (i = 0, k = 0; i < CONTROL_ACTIONS; i++, k += 4) {
        ControlMap *row = (ControlMap *)((u8 *)self + k);    /* the maps shifted to action i */

        row->keys[0] = v = -1;
        row->pads[0][0] = v;
        row->pads[1][0] = v;
        row->pads[2][0] = v;
        row->pads[3][0] = v;
        row->pads[4][0] = v;
        row->pads[5][0] = v;
        row->pads[6][0] = v;
        row->pads[7][0] = v;
        row->other[0] = v;
    }
}

/* 0x00121e60 (52 B) */
void ControlMap_KeyFor(ControlMap *self, s32 action, s32 *key)
{
    if (action < 0 || !(action < CONTROL_ACTIONS))
        *key = -1;
    else
        *key = self->keys[action];
}

/* 0x00121ea0 (88 B) a player's pad button */
void ControlMap_Lookup(ControlMap *self, s32 action, s32 *button, s32 player)
{
    if (action < 0 || !(action < CONTROL_ACTIONS) || !(player < 8))
        *button = -1;
    else
        *button = self->pads[player][action];
}

/* 0x00121f00 (52 B) */
void ControlMap_OtherFor(ControlMap *self, s32 action, s32 *code)
{
    if (action < 0 || !(action < CONTROL_ACTIONS))
        *code = -1;
    else
        *code = self->other[action];
}

/* 0x00121f40 (224 B) the codes given (up to a negative one) mapped to
   actions 0, 1, ... of a kind (0 the keyboard, 1 the third device, 2 a
   player's pad) */
void ControlMap_Set(ControlMap *self, s32 kind, s32 player, ...)
{
    va_list ap;
    s32 code, i;

    va_start(ap, player);
    for (i = 0; i < CONTROL_ACTIONS; i++) {
        code = va_arg(ap, s32);
        if (code < 0)
            break;
        switch (kind) {
        case 2:
            self->pads[player][i] = code;
            break;
        case 0:
            self->keys[i] = code;
            break;
        case 1:
            self->other[i] = code;
            break;
        }
    }
    va_end(ap);
}

/* ============================== the axis bindings */

/* 0x00122020 (152 B) an axis of range min..max with a dead zone of dead
   about center */
InputAxisBinding *ControlAxis_ctor(InputAxisBinding *self, float min, float max, float center,
                                   void *owner, float dead, s32 axis)
{
    ControlAxis_Reset(self);
    self->min = min;
    self->max = max;
    self->value = center;
    self->center = center;
    self->deadHigh = center + dead;
    self->deadLow = center - dead;
    self->owner = owner;
    self->axis = axis;
    return self;
}

/* 0x001220c0 (68 B) */
void ControlAxis_Reset(InputAxisBinding *self)
{
    self->value = 0.0f;
    self->center = 0.0f;
    self->min = 0.0f;
    self->max = 0.0f;
    self->deadHigh = 0.0f;
    self->deadLow = 0.0f;
    self->device = NULL;
    self->owner = NULL;
    self->axis = -1;
    self->lowCode = -1;
    self->highCode = -1;
    self->field_14 = 0;
    self->field_18 = 0;
    self->field_1c = 0.0f;
    self->field_20 = 0.0f;
}

/* 0x00122110 (12 B) */
void ControlAxis_SetCodes(InputAxisBinding *self, s32 low, s32 high)
{
    self->lowCode = low;
    self->highCode = high;
}

/* 0x00122120 (84 B) */
InputAxisBinding *ControlAxis_dtor(InputAxisBinding *self, short flag)
{
    if (self != NULL) {
        ControlAxis_Unbind(self);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00122180 (156 B) the device's value (0..max) mapped onto min..max,
   flat within the dead zone and stretched outside it */
void ControlAxis_SetValue(InputAxisBinding *self, float value, float max)
{
    float v = self->min + value / max * (self->max - self->min);

    if (!(v < self->deadHigh)) {
        v -= self->deadHigh;
        v *= (self->max - self->center) / (self->max - self->deadHigh);
        v += self->center;
    } else if (v <= self->deadLow) {
        v -= self->deadLow;
        v *= (self->center - self->min) / (self->deadLow - self->min);
        v += self->center;
    } else {
        v = self->center;
    }
    self->value = v;
}

/* 0x00122220 (68 B) the binding taken off its device */
void ControlAxis_Unbind(InputAxisBinding *self)
{
    if (GAME_CONTROL() != NULL && self->device != NULL)
        VIRTUAL_CALL(self->device, vptr, INPUT_SLOT_UNBIND, void (*)(InputDevice *, void *))(self->device,
                                                                                   self->owner);
}

/* 0x00122270 (276 B) the axis read from its pad (the analog bytes: left
   x, left y, right x - flipped - and right y) */
int ControlAxis_Poll(InputAxisBinding *self)
{
    PSXInputDevice *d = (PSXInputDevice *)self->device;
    u8 buf[32];
    s32 at;

    if (scePadRead(d->port, d->slot, buf) == 0)
        return 0;
    at = (self->axis == 0) ? 6 : (self->axis == 1) ? 7 : (self->axis == 2) ? 4 : 5;
    ControlAxis_SetValue(self, (self->axis == 2) ? 255.0f - (float)buf[at] : (float)buf[at], 255.0f);
    return 1;
}

/* ============================== ControlInterface */

/* 0x00122390 (208 B) */
ControlInterface *ControlInterface_ctor(ControlInterface *self)
{
    s32 i;

    self->vptr = CONTROLINTERFACE_VTABLE;
    self->field_0 = 0;
    self->field_4 = 0;
    self->current = NULL;
    for (i = 0; i < 8; i++) {
        self->devices[i] = NULL;
        self->slotDevice[i] = i;
        self->deviceSlot[i] = i;
    }
    self->other = NULL;
    self->inputs = NULL;
    self->maps = NULL;
    self->eventCount = 0;
    self->initialized = 0;
    self->addedCount = 0;
    self->addedCapacity = 0;
    self->addedData = NULL;
    self->addedFns = NULL;
    self->removedCount = 0;
    self->removedCapacity = 0;
    self->removedData = NULL;
    self->removedFns = NULL;
    return self;
}

/* 0x00122460 (124 B) vtable slot 0 */
ControlInterface *ControlInterface_dtor(ControlInterface *self, short flag)
{
    if (self != NULL) {
        self->vptr = CONTROLINTERFACE_VTABLE;
        if (self->initialized != 0) {
            if (self->maps != NULL) {
                Mem_Delete(self->maps);
                self->maps = NULL;
            }
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001224e0 (80 B) vtable slot 1: the action maps made; 1 */
int ControlInterface_Init(ControlInterface *self)
{
    ControlMap *m = (ControlMap *)Mem_New(sizeof(ControlMap), kFile, 341);

    if (m != NULL)
        m = (__typeof__(m))ControlMap_ctor(m);
    self->maps = (__typeof__(self->maps))m;
    return self->initialized = 1;
}

/* 0x00122530 (204 B) a callback for the devices added */
void ControlInterface_AddAddedFn(ControlInterface *self, ControlDeviceFn fn, void *data)
{
    if (self->addedCount >= self->addedCapacity) {
        self->addedData = (void **)Mem_Realloc(self->addedData, (self->addedCount + 1) * 4, kFile,
                                               365);
        self->addedFns = (ControlDeviceFn *)Mem_Realloc(self->addedFns,
                                                        (self->addedCount + 1) * 4, kFile, 366);
        self->addedCapacity = self->addedCount + 1;
    }
    self->addedData[self->addedCount] = data;
    self->addedFns[self->addedCount] = fn;
    self->addedCount++;
}

/* 0x00122600 (204 B) one for the devices removed */
void ControlInterface_AddRemovedFn(ControlInterface *self, ControlDeviceFn fn, void *data)
{
    if (self->removedCount >= self->removedCapacity) {
        self->removedData = (void **)Mem_Realloc(self->removedData,
                                                 (self->removedCount + 1) * 4, kFile, 380);
        self->removedFns = (ControlDeviceFn *)Mem_Realloc(self->removedFns,
                                                          (self->removedCount + 1) * 4, kFile,
                                                          381);
        self->removedCapacity = self->removedCount + 1;
    }
    self->removedData[self->removedCount] = data;
    self->removedFns[self->removedCount] = fn;
    self->removedCount++;
}

/* 0x001226d0 (132 B) (the last one moved into its place) */
void ControlInterface_RemoveAddedFn(ControlInterface *self, ControlDeviceFn fn, void *data)
{
    s32 i;

    for (i = 0; i < self->addedCount; i++) {
        if (self->addedFns[i] == fn) {
            self->addedFns[i] = self->addedFns[self->addedCount - 1];
            self->addedData[i] = self->addedData[self->addedCount - 1];
            self->addedCount--;
            return;
        }
    }
}

/* 0x00122760 (132 B) */
void ControlInterface_RemoveRemovedFn(ControlInterface *self, ControlDeviceFn fn, void *data)
{
    s32 i;

    for (i = 0; i < self->removedCount; i++) {
        if (self->removedFns[i] == fn) {
            self->removedFns[i] = self->removedFns[self->removedCount - 1];
            self->removedData[i] = self->removedData[self->removedCount - 1];
            self->removedCount--;
            return;
        }
    }
}

/* 0x001227f0 (144 B) */
void ControlInterface_DeviceAdded(ControlInterface *self, PSXInputDevice *dev, s32 slot)
{
    s32 i;

    for (i = 0; i < self->addedCount; i++)
        self->addedFns[i](dev, slot, self->addedData[i]);
}

/* 0x00122880 (144 B) */
void ControlInterface_DeviceRemoved(ControlInterface *self, PSXInputDevice *dev, s32 slot)
{
    s32 i;

    for (i = 0; i < self->removedCount; i++)
        self->removedFns[i](dev, slot, self->removedData[i]);
}

/* 0x00122910 (32 B) an owner id for an axis binding */
s32 ControlInterface_NextId(ControlInterface *self)
{
    s_nextId++;
    return s_nextId;
}

/* 0x00122930 (144 B) a key event queued */
void ControlInterface_QueueEvent(ControlInterface *self, s32 code, s32 kind, s32 state,
                                 s32 device)
{
    self->events[self->eventCount].code = code;
    self->events[self->eventCount].device = device;
    self->events[self->eventCount].kind = kind;
    self->events[self->eventCount].state = state;
    self->events[self->eventCount].modifiers = KEYMOD_ANY;
    self->eventCount++;
}

/* 0x001229c0 (264 B) vtable slot 2: the devices polled (the events
   queued), the pads rebound when one changed, the events handed on */
int ControlInterface_Poll(ControlInterface *self, float dt)
{
    s32 changed, i;

    self->eventCount = 0;
    if (self->inputs != NULL)
        DEV_CALL(self->inputs, INDEV_SLOT_POLL, void (*)(PSXInputDevice *))(self->inputs);
    if (self->other != NULL)
        DEV_CALL(self->other, INDEV_SLOT_POLL_DT, void (*)(PSXInputDevice *, float))(self->other,
                                                                                    dt);
    changed = 0;
    for (i = 0; i < 8; i++) {
        if (self->devices[i] == NULL)
            continue;
        DEV_CALL(self->devices[i], INDEV_SLOT_UPDATE, void (*)(PSXInputDevice *, float))(
            self->devices[i], dt);
        if (DEV_CALL(self->devices[i], INDEV_SLOT_CHANGED, int (*)(PSXInputDevice *))(
                self->devices[i]))
            changed = 1;
    }
    if (changed)
        ControlInterface_Rebind(self, 0);
    ControlInterface_Update(self);
    return 1;
}

/* the other device as CONTROL_OTHER reads it: its buttons at +0x1c */
typedef struct OtherDevice { u8 pad_00[0x1c]; InputButton buttons[1]; } OtherDevice;

/* 0x00122ad0 (608 B) the queued events handed to the game (its KeyDown and
   KeyUp), each with its button's state and the held modifiers */
int ControlInterface_Update(ControlInterface *self)
{
    s32 i;

    for (i = 0; i < self->eventCount; i++) {
        self->events[i].modifiers = (self->inputs == NULL) ? 0 : ((KeyboardDevice *)self->inputs)->modifiers;
        switch (self->events[i].kind) {
        case CONTROL_KEYBOARD:
            if (self->events[i].state == 0)
                VIRTUAL_CALL_AT(0x284, GAME_SLOT_KEY_DOWN, void (*)(void *, ControlEvent *, InputButton *))(
                    g_gameConfig, &self->events[i], &((KeyboardDevice *)self->inputs)->keys[self->events[i].code]);
            if (self->events[i].state == 1)
                VIRTUAL_CALL_AT(0x284, GAME_SLOT_KEY_UP, void (*)(void *, ControlEvent *, InputButton *))(
                    g_gameConfig, &self->events[i], &((KeyboardDevice *)self->inputs)->keys[self->events[i].code]);
            break;
        case CONTROL_OTHER:
            if (self->events[i].state == 0)
                VIRTUAL_CALL_AT(0x284, GAME_SLOT_KEY_DOWN, void (*)(void *, ControlEvent *, InputButton *))(
                    g_gameConfig, &self->events[i], &((OtherDevice *)self->other)->buttons[self->events[i].code]);
            if (self->events[i].state == 1)
                VIRTUAL_CALL_AT(0x284, GAME_SLOT_KEY_UP, void (*)(void *, ControlEvent *, InputButton *))(
                    g_gameConfig, &self->events[i], &((OtherDevice *)self->other)->buttons[self->events[i].code]);
            break;
        case CONTROL_PAD:
            if (self->events[i].state == 0)
                VIRTUAL_CALL_AT(0x284, GAME_SLOT_KEY_DOWN, void (*)(void *, ControlEvent *, InputButton *))(
                    g_gameConfig, &self->events[i], &((JoystickDevice *)self->devices[self->events[i].device])->buttons[self->events[i].code]);
            if (self->events[i].state == 1)
                VIRTUAL_CALL_AT(0x284, GAME_SLOT_KEY_UP, void (*)(void *, ControlEvent *, InputButton *))(
                    g_gameConfig, &self->events[i], &((JoystickDevice *)self->devices[self->events[i].device])->buttons[self->events[i].code]);
            break;
        }
    }
    /* no return statement: the original leaves $v0 alone (MWCC keeps the result
       register free of temporaries all through the function) */
}

/* 0x00122d30 (220 B) the pads reset (their queues drained, up to 50 each,
   with drain) */
void ControlInterface_Rebind(ControlInterface *self, s32 drain)
{
    s32 i, n;

    for (i = 0; i < 8; i++) {
        if (self->devices[i] == NULL)
            continue;
        DEV_CALL(self->devices[i], INDEV_SLOT_RESET, void (*)(PSXInputDevice *))(self->devices[i]);
        if (!drain)
            continue;
        n = 0;
        while (n++ < 50 && !DEV_CALL(self->devices[i], PAD_SLOT_EMPTY, int (*)(PSXInputDevice *))(
                               self->devices[i]))
            DEV_CALL(self->devices[i], PAD_SLOT_POP, void (*)(PSXInputDevice *))(self->devices[i]);
    }
}

/* 0x00122e10 (200 B) vtable slot 3: code held on a device of the kind */
int ControlInterface_IsHeld(ControlInterface *self, s32 code, s32 kind, s32 modifiers,
                            s32 device)
{
    PSXInputDevice *d;

    switch (kind) {
    case CONTROL_PAD:
        d = self->devices[device];
        {
            s32 r = d != NULL;

            if (r)
                r = DEV_CALL(d, PAD_SLOT_HELD, int (*)(PSXInputDevice *, s32, s32, void *))(
                        d, code, modifiers, NULL) != 0;
            return (u8)r;
        }
    case CONTROL_KEYBOARD:
        d = self->inputs;
        {
            s32 r = d != NULL;

            if (r)
                r = DEV_CALL(d, KEYS_SLOT_HELD, int (*)(PSXInputDevice *, s32, s32, void *))(
                        d, code, modifiers, NULL) != 0;
            return (u8)r;
        }
    case CONTROL_OTHER:
        d = self->other;
        {
            s32 r = d != NULL;

            if (r)
                r = DEV_CALL(d, OTHER_SLOT_HELD, int (*)(PSXInputDevice *, s32, s32, void *))(
                        d, code, modifiers, NULL) != 0;
            return (u8)r;
        }
    }
    return 0;
}

/* 0x00122ee0 (200 B) vtable slot 4: the action pressed on a device of the
   kind */
int ControlInterface_IsPressed(ControlInterface *self, s32 code, s32 kind, s32 modifiers,
                               s32 device)
{
    PSXInputDevice *d;

    switch (kind) {
    case CONTROL_PAD:
        d = self->devices[device];
        {
            s32 r = d != NULL;

            if (r)
                r = DEV_CALL(d, PAD_SLOT_PRESSED, int (*)(PSXInputDevice *, s32, s32, void *))(
                        d, code, modifiers, NULL) != 0;
            return (u8)r;
        }
    case CONTROL_KEYBOARD:
        d = self->inputs;
        {
            s32 r = d != NULL;

            if (r)
                r = DEV_CALL(d, KEYS_SLOT_PRESSED, int (*)(PSXInputDevice *, s32, s32, void *))(
                        d, code, modifiers, NULL) != 0;
            return (u8)r;
        }
    case CONTROL_OTHER:
        d = self->other;
        {
            s32 r = d != NULL;

            if (r)
                r = DEV_CALL(d, OTHER_SLOT_PRESSED, int (*)(PSXInputDevice *, s32, s32, void *))(
                        d, code, modifiers, NULL) != 0;
            return (u8)r;
        }
    }
    return 0;
}

/* 0x00122fb0 (196 B) vtable slot 5: the action pressed on the first pad,
   the keyboard or the third device */
int ControlInterface_AnyPressed(ControlInterface *self, s32 code, s32 modifiers)
{
    PSXInputDevice *d;
    int r;

    d = self->devices[0];
    r = d != NULL;
    if (r)
        r = DEV_CALL(d, PAD_SLOT_PRESSED, int (*)(PSXInputDevice *, s32, s32, void *))(
                         d, code, modifiers, NULL) != 0;
    if (!r) {
        d = self->inputs;
        r = d != NULL;
        if (r)
            r = DEV_CALL(d, KEYS_SLOT_PRESSED, int (*)(PSXInputDevice *, s32, s32, void *))(
                d, code, modifiers, NULL) != 0;
    }
    if (!r) {
        d = self->other;
        r = d != NULL;
        if (r)
            r = DEV_CALL(d, OTHER_SLOT_PRESSED, int (*)(PSXInputDevice *, s32, s32, void *))(
                d, code, modifiers, NULL) != 0;
    }
    return (u8)r;
}

/* 0x00123080 (72 B) vtable slot 6: a pad's button held (any modifiers) */
int ControlInterface_PadHeld(ControlInterface *self, s32 code, s32 device)
{
    PSXInputDevice *d = self->devices[device];

    u8 r = d != NULL;

    if (r)
        r = DEV_CALL(d, PAD_SLOT_HELD, int (*)(PSXInputDevice *, s32, s32,
                                                                 void *))(d, code, KEYMOD_ANY,
                                                                          NULL) != 0;
    return r;
}

/* 0x001230d0 (72 B) vtable slot 7: a pad's action pressed */
int ControlInterface_PadPressed(ControlInterface *self, s32 code, s32 device)
{
    PSXInputDevice *d = self->devices[device];

    u8 r = d != NULL;

    if (r)
        r = DEV_CALL(d, PAD_SLOT_PRESSED, int (*)(PSXInputDevice *, s32, s32,
                                                                    void *))(d, code, KEYMOD_ANY,
                                                                             NULL) != 0;
    return r;
}

/* 0x00123120 (132 B) an action's code of a kind (0 the keyboard's, 1 a
   pad's - player not passed, as the original - 2 the third device's); -1
   unmapped */
s32 ControlInterface_MapLookup(ControlInterface *self, s32 action, s32 kind, s32 player)
{
    s32 code;

    if (self->maps == NULL)
        return -1;
    switch (kind) {
    case 2:
        ControlMap_Lookup(self->maps, action, &code, player);
        break;
    case 0:
        ControlMap_KeyFor(self->maps, action, &code);
        break;
    case 1:
        ControlMap_OtherFor(self->maps, action, &code);
        break;
    default:
        code = -1;
        break;
    }
    return code;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *ControlInterface_typeinfo[2] = { "ControlInterface", 0 };    /* 0x0041e1a8 */
void *ControlInterface_vtable[] = {           /* 0x00451f50 */
    (void *)ControlInterface_typeinfo, 0, (void *)ControlInterface_dtor, (void *)ControlInterface_Init,
    (void *)ControlInterface_Poll, (void *)ControlInterface_IsHeld, (void *)ControlInterface_IsPressed,
    (void *)ControlInterface_AnyPressed, (void *)ControlInterface_PadHeld,
    (void *)ControlInterface_PadPressed,
};
