/* InputDevice.cpp - curated reconstruction of TU "InputDevice.cpp"
 * (0x136760-0x137c7f, asserts at 0x41e8a0): the input device bases -
 * InputDevice, JoystickDevice (a pad's buttons, axes, axis history and the
 * control axes bound to its axes; actions looked up in the controls'
 * button maps, negative actions the axes' ends) and KeyboardDevice (keys
 * and the modifier check the pad's buttons are filtered by) - and the
 * ContainerList copy their binding lists use. Both derive from the PS2
 * device base PSXDevice (PSXJoystickDevice.cpp). See curated/input_device.h.
 * The HiResMeter TU ends before it; LightEmitter.cpp follows at 0x137c80.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/input_device.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_control.h"        /* PSXControl */
#include "curated/psx_render.h"         /* Mem_*, memcpy, g_gameConfig */

extern void *__construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count); /* 0x0034d0d0 */
extern void  __destroy_arr(void *array, void *dtor, u32 size, u32 count);      /* 0x0034d060 */
extern int   DIntr(void);                                                       /* FUN_00362de0 */
extern int   EIntr(void);                                                       /* FUN_00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */

static const char kFile[] = "InputDevice.cpp";
static const char kListFile[] = "ContainerList.h";

#define INPUTDEVICE_VTABLE      (InputDevice_vtable)
#define KEYBOARD_VTABLE         (KeyboardDevice_vtable)
#define JOYSTICK_VTABLE         (JoystickDevice_vtable)
#define GAME_SLOT_GET_BOOL      0x64    /* the settings' (key, def) */
#define GAME_CONTROL()          ((PSXControl *)*(void **)((u8 *)g_gameConfig + 4))
#define GAME_KEY_OPTION()       ((*((u8 *)g_gameConfig + 0x22c) >> 2) & 1)
#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define AXIS_LOW                16384.0f        /* a quarter of the axis */
#define AXIS_HIGH               49152.0f        /* three quarters */
#define ACTION_AXIS_FIRST       (-13)           /* -2 - 2i: axis i low, -3 - 2i: high */

ContainerList *ContainerList_Binding_ctor(ContainerList *self);
int   ContainerList_Binding_Init(ContainerList *self, s32 capacity, s32 growBy);
int   ContainerList_Binding_Add(ContainerList *self, InputAxisBinding *item);
int   ContainerList_Binding_Remove(ContainerList *self, InputAxisBinding *item);
InputAxisBinding *ContainerList_Binding_Get(ContainerList *self, s32 i);
int   ContainerList_Binding_Grow(ContainerList *self, s32 capacity);

/* the ms clock: timer 0 counts at 576 kHz, 0xe100 a wrap (inlined) */
static inline u32 Timer_Ms(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (u32)((float)(n * 57600 + c) * 0.0017361111f);
}

/* ============================== InputDevice */

/* 0x00136760 (188 B) */
InputDevice *InputDevice_ctor(InputDevice *self, s32 kind)
{
    self->vptr = INPUTDEVICE_VTABLE;
    BIT_OF(self->caps, 0, 0) = 0;
    BIT_OF(self->caps, 0, 1) = 0;
    BIT_OF(self->caps, 0, 2) = 0;
    BIT_OF(self->caps, 0, 3) = 0;
    BIT_OF(self->caps, 0, 4) = 0;
    BIT_OF(self->caps, 0, 5) = 0;
    self->defs = NULL;
    self->type = 0;
    self->buttonCount = 0;
    self->kind = kind;
    self->deviceType = -1;
    return self;
}

/* 0x00136820 (116 B) vtable slot 1 */
InputDevice *InputDevice_dtor(InputDevice *self, short flag)
{
    if (self != NULL) {
        self->vptr = INPUTDEVICE_VTABLE;
        if (self->defs != NULL)
            Mem_Free(self->defs, kFile, 0x16);
        self->defs = NULL;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* ============================== JoystickDevice */

/* 0x001368a0 (788 B) (built without optimization) player's pad: cleared,
   its axes' binding lists made, "JoyDirectionFlipped" read from the
   settings */
JoystickDevice *JoystickDevice_ctor(JoystickDevice *volatile self, s32 player)
{
    s32 i, j;

    PSXDevice_ctor(&self->base, 2);
    self->base.vptr = JOYSTICK_VTABLE;
    __construct_array(self->axisBindings, (void *)ContainerList_Binding_ctor,
                      (void *)ContainerList_Binding_dtor, sizeof(ContainerList), 6);
    self->player = player;
    self->historyIndex = 0;
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 16; j++) {
            self->history[i][j].value = 0.0f;
            self->history[i][j].ms = 0;
        }
    }
    for (i = 0; i < 6; i++) {
        self->axes[i] = 0.0f;
        ContainerList_Binding_Init(&self->axisBindings[i], 1, 1);
    }
    for (i = 0; i < 32; i++) {
        self->buttons[i].down = 0;
        self->buttons[i].value = 0.0f;
    }
    BIT_OF(self->flags, 0, 0) = VIRTUAL_CALL_AT(0x284, GAME_SLOT_GET_BOOL, int (*)(void *, const char *, s32))(g_gameConfig, "JoyDirectionFlipped", 0);
    return self;
}

/* 0x00136bc0 (84 B) the binding lists' (an inline emitted here) */
ContainerList *ContainerList_Binding_dtor(ContainerList *self, short flag)
{
    if (self != NULL) {
        Mem_FreeUntagged(self->items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00136c20 (124 B) vtable slot 1 */
JoystickDevice *JoystickDevice_dtor(JoystickDevice *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = JOYSTICK_VTABLE;
        __destroy_arr(self->axisBindings, (void *)ContainerList_Binding_dtor, sizeof(ContainerList),
                      6);
        PSXDevice_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00136ca0 (268 B) vtable slot 2: button's state (into out) when pressed
   with the keyboard's modifiers matching (no keyboard: only 0, none or
   any taken); out's down is 1 either way, as the original */
int JoystickDevice_GetButton(JoystickDevice *self, s32 button, s32 modifiers, InputButton *out)
{
    KeyboardDevice *kb = (KeyboardDevice *)GAME_CONTROL()->base.inputs;

    if (kb != NULL) {
        if (!KeyboardDevice_CheckModifiers(kb, modifiers))
            return 0;
    } else if (modifiers != 0 && modifiers != KEYMOD_NONE && modifiers != KEYMOD_ANY) {
        return 0;
    }
    if (self->buttons[button].down == 1) {
        if (out != NULL) {
            out->down = ((__typeof__(self->buttons[0]) *)self->buttons)[button].down;
            out->value = self->buttons[button].value;
            out->times[0] = self->buttons[button].times[0];
            out->times[1] = self->buttons[button].times[1];
            out->times[2] = self->buttons[button].times[2];
            out->times[3] = self->buttons[button].times[3];
        }
        return 1;
    }
    if (out != NULL) {
        out->down = 1;
        out->value = 0.0f;
        out->times[0] = 0;
        out->times[1] = 0;
        out->times[2] = 0;
        out->times[3] = 0;
    }
    return 0;
}

/* 0x00136db0 (252 B) binding driven by its axis: its ends become actions
   -2 - 2 axis and -3 - 2 axis */
int JoystickDevice_BindAxis(JoystickDevice *self, InputAxisBinding *binding, float a, float b)
{
    binding->device = &self->base;
    binding->field_1c = a;
    binding->field_20 = b;
    ContainerList_Binding_Add(&self->axisBindings[binding->axis], binding);
    switch (binding->axis) {
    case 0:
        ControlAxis_SetCodes(binding, -2, -3);
        break;
    case 1:
        ControlAxis_SetCodes(binding, -5, -4);
        break;
    case 2:
        ControlAxis_SetCodes(binding, -7, -6);
        break;
    case 3:
        ControlAxis_SetCodes(binding, -9, -8);
        break;
    case 4:
        ControlAxis_SetCodes(binding, -0xb, -0xa);
        break;
    case 5:
        ControlAxis_SetCodes(binding, -0xd, -0xc);
        break;
    }
    return 1;
}

/* 0x00136eb0 (176 B) vtable slot 0: owner's bindings dropped (the one
   moved into a removed one's place is skipped, as the original) */
void JoystickDevice_Unbind(JoystickDevice *self, void *owner)
{
    InputAxisBinding *b;
    s32 i, j;

    for (i = 0; i < 6; i++) {
        for (j = 0; j < self->axisBindings[i].count; j++) {
            b = ContainerList_Binding_Get(&self->axisBindings[i], j);
            if (b->owner == owner)
                ContainerList_Binding_Remove(&self->axisBindings[i], b);
        }
    }
}

/* 0x00136f60 (152 B) axis's value (of max) to its bindings */
void JoystickDevice_SetAxis(JoystickDevice *self, s32 axis, float value, float max)
{
    s32 i;

    for (i = 0; i < self->axisBindings[axis].count; i++)
        ControlAxis_SetValue(ContainerList_Binding_Get(&self->axisBindings[axis], i), value, max);
}

/* 0x00137000 (1008 B) vtable slot 3: action's state - a negative action an
   axis end (beyond a quarter of its range), another the button the
   controls' map gives this player */
int JoystickDevice_GetAction(JoystickDevice *self, s32 action, s32 modifiers, InputButton *out)
{
    ControlMap *maps;
    s32 button;

    if (action < 0) {
        switch (action) {
        case -2:
            return (u8)(BIT_OF(self->base.caps, 0, 0) && self->axes[0] < AXIS_LOW);
        case -3:
            return (u8)(BIT_OF(self->base.caps, 0, 0) && self->axes[0] > AXIS_HIGH);
        case -4:
            return (u8)(BIT_OF(self->base.caps, 0, 1) && self->axes[1] < AXIS_LOW);
        case -5:
            return (u8)(BIT_OF(self->base.caps, 0, 1) && self->axes[1] > AXIS_HIGH);
        case -6:
            return (u8)(BIT_OF(self->base.caps, 0, 2) && self->axes[2] < AXIS_LOW);
        case -7:
            return (u8)(BIT_OF(self->base.caps, 0, 2) && self->axes[2] > AXIS_HIGH);
        case -8:
            return (u8)(BIT_OF(self->base.caps, 0, 3) && self->axes[3] < AXIS_LOW);
        case -9:
            return (u8)(BIT_OF(self->base.caps, 0, 3) && self->axes[3] > AXIS_HIGH);
        case -0xa:
            return (u8)(BIT_OF(self->base.caps, 0, 4) && self->axes[4] < AXIS_LOW);
        case -0xb:
            return (u8)(BIT_OF(self->base.caps, 0, 4) && self->axes[4] > AXIS_HIGH);
        case -0xc:
            return (u8)(BIT_OF(self->base.caps, 0, 5) && self->axes[5] < AXIS_LOW);
        case -0xd:
            return (u8)(BIT_OF(self->base.caps, 0, 5) && self->axes[5] > AXIS_HIGH);
        default:
            return 0;
        }
    }
    maps = GAME_CONTROL()->base.maps;
    if (maps == NULL)
        return 0;
    ControlMap_Lookup(maps, action, &button, self->player);
    if (button == -1)
        return 0;
    return VIRTUAL_CALL(self, base.vptr, INPUT_SLOT_GET_BUTTON, int (*)(JoystickDevice *, s32, s32, InputButton *))(self, button, modifiers, out);
}

/* 0x001373f0 (72 B) vtable slot 4: button reads a pressure */
int JoystickDevice_HasPressure(JoystickDevice *self, u32 button)
{
    if (!(button < (u32)self->base.buttonCount))
        return 0;
    if (!(self->base.defs))
        return 0;
    return self->base.defs[button].flags & INPUT_BUTTON_PRESSURE;
}

/* 0x00137440 (100 B) vtable slot 5: action's button reads a pressure */
int JoystickDevice_ActionHasPressure(JoystickDevice *self, s32 action)
{
    s32 button;

    ControlMap_Lookup(GAME_CONTROL()->base.maps, action, &button, self->player);
    if (button == -1)
        return 0;
    return VIRTUAL_CALL(self, base.vptr, INPUT_SLOT_HAS_PRESSURE, int (*)(JoystickDevice *, s32))(
        self, button);
}

/* ============================== KeyboardDevice */

/* 0x001374b0 (872 B) (built without optimization) 0x100 keys, up since
   now */
KeyboardDevice *KeyboardDevice_ctor(KeyboardDevice *volatile self)
{
    u32 now;
    s32 i;

    PSXDevice_ctor(&self->base, 0);
    self->base.vptr = KEYBOARD_VTABLE;
    __construct_array(self->bindings, (void *)ContainerList_Binding_ctor,
                      (void *)ContainerList_Binding_dtor, sizeof(ContainerList), 6);
    now = Timer_Ms();
    self->base.buttonCount = 0x100;
    for (i = 0; i < 0x100; i++) {
        self->keys[i].down = 0;
        self->keys[i].times[0] = now;
        self->keys[i].times[1] = now;
        self->keys[i].times[2] = now;
        self->keys[i].times[3] = now;
    }
    for (i = 0; i < 6; i++)
        ContainerList_Binding_Init(&self->bindings[i], 1, 1);
    self->modifiers = 0;
    self->connected = 1;
    return self;
}

/* 0x00137820 (176 B) vtable slot 0 (as JoystickDevice's) */
void KeyboardDevice_Unbind(KeyboardDevice *self, void *owner)
{
    InputAxisBinding *b;
    s32 i, j;

    for (i = 0; i < 6; i++) {
        for (j = 0; j < self->bindings[i].count; j++) {
            b = ContainerList_Binding_Get(&self->bindings[i], j);
            if (b->owner == owner)
                ContainerList_Binding_Remove(&self->bindings[i], b);
        }
    }
}

/* 0x001378d0 (192 B) the held modifiers match: KEYMOD_ANY always,
   KEYMOD_NONE none held, KEYMOD_EXACT with bits exactly those, other
   bits any of them; KEYMOD_OPTIONAL only with the game's key option (then
   key 0x35 held matches it) */
int KeyboardDevice_CheckModifiers(KeyboardDevice *self, s32 modifiers)
{
    u8 option = BIT_OF(*((u8 *)g_gameConfig + 0x22c), 0, 2);

    if (!option && (modifiers & KEYMOD_OPTIONAL))
        return 0;
    if (modifiers == KEYMOD_ANY)
        return 1;
    if (option && modifiers == KEYMOD_OPTIONAL && self->keys[0x35].down == 1)
        return 1;
    if (modifiers == KEYMOD_NONE)
        return (self->modifiers != 0) ^ 1;
    if (!(modifiers & KEYMOD_EXACT))
        return (self->modifiers & modifiers) != 0;
    return ((self->modifiers | KEYMOD_EXACT) == (u32)modifiers);
}

/* 0x00137990 (124 B) vtable slot 1 */
KeyboardDevice *KeyboardDevice_dtor(KeyboardDevice *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = KEYBOARD_VTABLE;
        __destroy_arr(self->bindings, (void *)ContainerList_Binding_dtor, sizeof(ContainerList), 6);
        PSXDevice_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* ============================== ContainerList<InputAxisBinding *> (the
   template's functions emitted at the TU's end) */

/* 0x00137a10 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_Binding_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00137a40 (124 B) allocates capacity slots */
int ContainerList_Binding_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00137ac0 (124 B) appends, growing by growBy */
int ContainerList_Binding_Add(ContainerList *self, InputAxisBinding *item)
{
    if (!(self->count < self->capacity ||
        ContainerList_Binding_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x00137b40 (124 B) item replaced by the last */
int ContainerList_Binding_Remove(ContainerList *self, InputAxisBinding *item)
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

/* 0x00137bc0 (20 B) */
InputAxisBinding *ContainerList_Binding_Get(ContainerList *self, s32 i)
{
    return (InputAxisBinding *)self->items[i];
}

/* 0x00137be0 (152 B) reallocates to capacity slots */
int ContainerList_Binding_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity))
        return 0;
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *InputDevice_typeinfo[2] = { "InputDevice", 0 };         /* 0x0041e8c0 */
static const char kInputDeviceTypeName[] = "InputDevice";          /* 0x0041e940 */
static const void *InputDevice_typeinfo_41e950[2] = { kInputDeviceTypeName, 0 };         /* 0x0041e950 */
static const void *PSXInputDevice_typeinfo_bases[] = {       /* 0x0041e968 */
    (void *)InputDevice_typeinfo_41e950, 0, 0, 0,
};
static const void *PSXInputDevice_typeinfo[2] = { "PSXInputDevice", PSXInputDevice_typeinfo_bases };      /* 0x0041e978 */
static const void *KeyboardDevice_typeinfo_bases[] = {       /* 0x0041e990 */
    (void *)InputDevice_typeinfo_41e950, 0, (void *)PSXInputDevice_typeinfo, 0, 0, 0,
};
static const void *KeyboardDevice_typeinfo[2] = { "KeyboardDevice", KeyboardDevice_typeinfo_bases };      /* 0x0041e9a8 */
static const void *JoystickDevice_typeinfo_bases[] = {       /* 0x0041e9c0 */
    (void *)InputDevice_typeinfo_41e950, 0, (void *)PSXInputDevice_typeinfo, 0, 0, 0,
};
static const void *JoystickDevice_typeinfo[2] = { "JoystickDevice", JoystickDevice_typeinfo_bases };      /* 0x0041e9d8 */
void *InputDevice_vtable[] = {                /* 0x00452350 */
    (void *)InputDevice_typeinfo, 0, 0, (void *)InputDevice_dtor,
};
void *KeyboardDevice_vtable[] = {             /* 0x00452360 */
    (void *)KeyboardDevice_typeinfo, 0, (void *)KeyboardDevice_Unbind, (void *)KeyboardDevice_dtor,
};
void *JoystickDevice_vtable[] = {             /* 0x00452390 */
    (void *)JoystickDevice_typeinfo, 0, (void *)JoystickDevice_Unbind, (void *)JoystickDevice_dtor,
    (void *)JoystickDevice_GetButton, (void *)JoystickDevice_GetAction, (void *)JoystickDevice_HasPressure,
    (void *)JoystickDevice_ActionHasPressure,
};
