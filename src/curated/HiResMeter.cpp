/* HiResMeter.cpp - curated reconstruction of the code at 0x136330-0x13675f
 * (no asserts; named by its typeinfo): HiResMeter, the profiler
 * g_profiler - up to 150 named timers (see curated/hires_meter.h) listed
 * on a page of the debug console once a tick, after the last viewport.
 * The code before it (to 0x13632f) belongs to another TU; InputDevice.cpp
 * follows at 0x136760.
 *
 * Checked against the disassembly.
 */
#include "curated/hires_meter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/debug_console.h"      /* DebugConsole_* */
#include "curated/psx_render.h"         /* Mem_*, g_gameConfig */

/* Stand-in: the original TU had, before the functions below, one the linker
   dropped as unused, and which is not known. All that is left of it is that it
   made a runtime call with two integer arguments (a double or 64-bit
   operation): the compiler never clears its mask of runtime-call argument
   registers, so every later runtime call of the TU lists $a0 and $a1 and no
   temporary is put there. Unused: its own section, which the linker drops
   again. */
static double Stripped_RuntimeCall(double a, double b)
{
    return a * b;
}

/* the profiler (the static initializer 0x0044ca60 builds it with 0 and registers its destructor) */
HiResMeter g_hiResMeter(0);                         /* 0x0047a790 */
HiResMeter *g_profiler = &g_hiResMeter;             /* 0x00404810 */


#define HIRESMETER_VTABLE       (HiResMeter_vtable)
#define CFG_CONSOLE             0x014   /* the debug console */
#define CFG_VIEWPORTS           0x26c
#define CFG_VIEWPORT_INDEX      0x270
#define CONSOLE_S32(c, off)     (*(s32 *)((u8 *)(c) + (off)))
#define CONSOLE_NEXT_PAGE       0x1940  /* the pages handed out */
#define CONSOLE_PAGE            0x1944  /* the page shown */
#define MS_PER_COUNT            0.0017361111f   /* timer 0 at 576 kHz */

/* 0x00136330 (132 B) (built without optimization) enabled when slot 10
   answers */
HiResMeter *HiResMeter_ctor(HiResMeter *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = HIRESMETER_VTABLE;
    self->page = -1;
    self->msPerCount = 0.0f;
    HiResMeter_ResetAll(self);
    if (VIRTUAL_CALL(self, base.vptr, GO_SLOT_SELF, HiResMeter *(*)(HiResMeter *))(self) != NULL)
        self->enabled = 1;
    else
        self->enabled = 0;
    return self;
}

/* 0x001363c0 (96 B) vtable slot 0 */
HiResMeter *HiResMeter_dtor(HiResMeter *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = HIRESMETER_VTABLE;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00136420 (52 B) vtable slot 10: the counts' length set */
HiResMeter *HiResMeter_Self(HiResMeter *self)
{
    GameObject_Self(&self->base);
    self->msPerCount = MS_PER_COUNT;
    return self;
}

/* 0x00136460 (56 B) the tick's counts cleared */
void HiResMeter_ClearTick(HiResMeter *self)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        self->timers[i].callsThisTick = 0.0f;
        self->timers[i].msThisTick = 0.0f;
    }
}

/* 0x001364a0 (52 B) timer i's figures cleared */
void HiResMeter_Reset(HiResMeter *self, s32 i)
{
    self->timers[i].calls = 0.0f;
    self->timers[i].ms = 0.0f;
    self->timers[i].start = 0;
    self->timers[i].callsThisTick = 0.0f;
    self->timers[i].msThisTick = 0.0f;
    self->timers[i].msTotal = 0.0f;
    self->timers[i].ticks = 0.0f;
    self->timers[i].peak = 0.0f;
}

/* 0x001364e0 (76 B) every timer cleared and unnamed */
void HiResMeter_ResetAll(HiResMeter *self)
{
    s32 i;

    for (i = 0; i < HIRES_TIMERS; i++) {
        self->timers[i].calls = 0.0f;
        self->timers[i].ms = 0.0f;
        self->timers[i].start = 0;
        self->timers[i].callsThisTick = 0.0f;
        self->timers[i].msThisTick = 0.0f;
        self->timers[i].msTotal = 0.0f;
        self->timers[i].ticks = 0.0f;
        self->timers[i].peak = 0.0f;
        self->timers[i].name[0] = '\0';
    }
    self->count = 0;
    self->current = 0;
}

/* 0x00136530 (548 B) vtable slot 16: after the last viewport, the timers
   of the console page shown listed (calls and ms this tick, ms a tick,
   a call's peak and average; a timer of another page cleared) and the
   tick's counts cleared */
int HiResMeter_Render3D(HiResMeter *self)
{
    float perCall, perTick;
    s32 shown, page, i;
    HiResTimer *t;

    if (GAMECFG_S32(CFG_VIEWPORT_INDEX) == GAMECFG_S32(CFG_VIEWPORTS) - 1) {
        if ((*(void **)((u8 *)g_gameConfig + CFG_CONSOLE)) != NULL) {
            if (self->page < 0)
                self->page = CONSOLE_S32((*(void **)((u8 *)g_gameConfig + CFG_CONSOLE)), CONSOLE_NEXT_PAGE)++;
            shown = CONSOLE_S32((*(void **)((u8 *)g_gameConfig + CFG_CONSOLE)), CONSOLE_PAGE);
            if (shown == self->page)
                DebugConsole_Title((*(void **)((u8 *)g_gameConfig + CFG_CONSOLE)), self->page,
                                   "Timers [CallsThisTick->MSThisTick(MSPerTick)](Per call Peak/Avg)");
            for (i = 0; i < self->count; i++) {

                t = &self->timers[i];
                page = (t->page == -1) ? self->page : t->page;
                if (t->calls <= 0.0f)
                    continue;
                if (page != shown) {
                    HiResMeter_Reset(self, i);
                    continue;
                }
                perCall = t->ms / t->calls;
                t->ticks += 1.0f;
                perTick = (t->msTotal += t->msThisTick) / t->ticks;
                DebugConsole_Print((*(void **)((u8 *)g_gameConfig + CFG_CONSOLE)), page,
                                   "%19.19s[%4.0f -> %5.2f (%5.2f)] (%5.2f / %7.5f)ms", t->name,
                                   t->callsThisTick, t->msThisTick, perTick, t->peak, perCall);
            }
        }
        HiResMeter_ClearTick(self);
    }
    return 1;
}
#pragma opt_strength_reduction reset

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041e848 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041e860 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041e870 */
static const void *HiResMeter_typeinfo_bases[] = {           /* 0x0041e880 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *HiResMeter_typeinfo[2] = { "HiResMeter", HiResMeter_typeinfo_bases };          /* 0x0041e898 */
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
void *HiResMeter_vtable[] = {                 /* 0x004522d0 */
    (void *)HiResMeter_typeinfo, 0, (void *)HiResMeter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)HiResMeter_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)HiResMeter_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
