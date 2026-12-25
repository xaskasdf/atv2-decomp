/* PSXMain.cpp - curated reconstruction of the start-up code at
 * 0x155ff0-0x1565ef (no asserts; our name): main, the timer 0 interrupt
 * that keeps the time, the IOP modules loaded, and the power-off thread
 * (Sony's sample, nearly as is). PSXInputDeviceType.cpp ends before it;
 * the platform code curated from 0x1565f0 follows.
 *
 * main sets timer 0 to interrupt every 0xe100 counts (the overflows
 * counted in g_timer0Overflows: the ms clock is overflows x 57600 plus
 * the count, over 576), reboots the IOP with IOPRP255.IMG, sets the CD
 * or DVD mode, loads the modules (pads, memory cards, multitap, sound,
 * USB keyboard, DEV9), opens the multitap ports, resets the GS and the
 * devices, then runs the game: its Startup, PSXGame_Initialize, its
 * frame (slot 11) until it ends, and its shutdown (slot 18).
 *
 * Checked against the disassembly.
 */
#include "curated/vcall.h"
#include "curated/psx_control.h"        /* g_padHub, PSXPadHub_Update */
#include "curated/psx_render.h"         /* g_gameConfig, snprintf */
#include "curated/ee_ops.h"

/* EE kernel and SDK */
typedef struct ThreadParam {
    int         status;             /* +0x00 */
    void      (*entry)(void *);     /* +0x04 */
    void       *stack;              /* +0x08 */
    int         stackSize;          /* +0x0c */
    void       *gpReg;              /* +0x10 */
    int         initPriority;       /* +0x14 */
    int         currentPriority;    /* +0x18 */
    u32         attr;               /* +0x1c */
    u32         option;             /* +0x20 */
    int         waitType;           /* +0x24 */
    int         waitId;             /* +0x28 */
    int         wakeupCount;        /* +0x2c */
} ThreadParam;

typedef struct SemaParam {
    int         count;              /* +0x00 */
    int         maxCount;           /* +0x04 */
    int         initCount;          /* +0x08 */
    int         waitThreads;        /* +0x0c */
    u32         attr;               /* +0x10 */
    u32         option;             /* +0x14 */
} SemaParam;

extern "C" int scePrintf(const char *fmt, ...);                                      /* 0x0035c240 */
extern void  exit(int code);                                                    /* 0x0036abd8 */
extern int   CreateThread(ThreadParam *param);                                  /* 0x00359fa0 */
extern int   StartThread(int tid, void *arg);                                   /* 0x00359fc0 */
extern int   ChangeThreadPriority(int tid, int priority);                       /* 0x0035a030 */
extern int   GetThreadId(void);                                                 /* 0x0035a090 */
extern int   CreateSema(SemaParam *param);                                      /* 0x0035a1a0 */
extern int   iSignalSema(int sid);                                              /* 0x0035a1d0 */
extern int   WaitSema(int sid);                                                 /* 0x0035a1e0 */
extern int   AddIntcHandler(int cause, int (*handler)(int), int next);          /* FUN_00359e80 */
extern int   EnableIntc(int cause);                                             /* FUN_0035ace8 */
extern void  sceSifInitRpc(int mode);                                           /* 0x0035c9e8 */
extern int   sceSifRebootIop(const char *img);                                  /* 0x00362458 */
extern int   sceSifSyncIop(void);                                               /* 0x00362420 */
extern int   sceSifInitIopHeap(void);                                           /* 0x00361008 */
extern int   sceFsReset(void);                                         /* 0x0035e218 */
extern int   sceDevctl(const char *name, int cmd, const void *arg, u32 arglen, void *buf,
                       u32 buflen);                                             /* 0x00360a28 */
extern int   sceCdInit(int mode);                                               /* 0x00376128 */
extern int   sceCdMmode(int media);                                             /* 0x00376600 */
extern int   sceCdGetDiskType(void);                                            /* 0x003768d8 */
extern int   sceCdPowerOff(int *stat);                                          /* 0x00376b78 */
extern void *sceCdPOffCallback(void (*func)(void *), void *arg);               /* 0x00375838 */
extern int   scePadInit(int mode);                                              /* 0x00377320 */
extern int   sceMtapInit(void);                                                 /* 0x003785c8 */
extern int   sceMtapPortOpen(int port);                                         /* 0x00378848 */
extern int   sceMtapGetConnection(int port);                                    /* 0x00378928 */
extern int   sceMcInit(void);                                            /* 0x00378a70 */
extern int   sceGsResetGraph(s16 mode, s16 inter, s16 omode, s16 ffmode);       /* FUN_0034f6e0 */
extern void  sceGsResetPath(void);                                              /* FUN_0034f880 */
extern int   sceGsSyncV(int mode);                                              /* 0x0034f8e8 */
extern int   sceDmaReset(int mode);                                             /* FUN_0034fb00 */
extern void  sceVpu0Reset(void);                                             /* 0x00351c00 (libdev) */
extern void  sceDev_003501e0(void);                                             /* 0x003501e0 (libdev) */
extern void  sceDev_00350690(void);                                             /* 0x00350690 (libdev) */
extern void  sceDevVif1Reset(void);                                             /* FUN_00350b30 */
extern void  sceIpuInit(void);                                             /* 0x00359b10 */
extern void  EzNetCtl_DownInterface(int mode);                                  /* 0x003b2a00 the
                                                                                   network brought
                                                                                   down */
extern int   LoadModule(const char *name);                                      /* 0x00333c80 */
extern int   LoadModuleArgs(const char *name, s32 argLen, const char *args,
                            int *result);                                       /* 0x00333bf0 */
extern void  Mem_Init(void);                                                    /* 0x00103af0 */
extern void  Runtime_InitStatics(void);                                              /* 0x00107060 */
extern void  Runtime_DestroyStatics(void);                                             /* 0x00107090 */
typedef struct PSXGame PSXGame;
extern int   PSXGame_Initialize(PSXGame *self, char *error);                    /* 0x00153680 */
extern char  _gp[];

/* timer 0 and 1 registers, the IPU's control */
#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define T0_MODE                 (*(volatile u32 *)0x10000010)
#define T0_COMP                 (*(volatile u32 *)0x10000020)
#define T1_MODE                 (*(volatile u32 *)0x10000810)
#define IPU_CTRL                (*(volatile u32 *)0x10002010)
#define GS_BGCOLOR              (*(volatile u64 *)0x120000e0)
#define INTC_TIM0               9
#define T_MODE_BUSCLK_256       0x002
#define T_MODE_CUE              0x080
#define T_MODE_CMPE             0x100
#define T_MODE_OVFE             0x200
#define T_MODE_EQUF             0x400
#define TIMER0_PERIOD           0xe100

/* the game's (g_gameConfig) vtable at +0x284 */
#define GAME_SLOT_STARTUP       0x10
#define GAME_SLOT_FRAME         0x34
#define GAME_SLOT_SHUTDOWN      0x50
#define GAME_CALL(slot)         (VIRTUAL_CALL_AT(0x284, (slot), int (*)(void *))( \
                                     g_gameConfig))

volatile u32 g_timer0Overflows;                 /* 0x00488f38 */
s32          g_argc;                            /* 0x00488f40 */
char       **g_argv;                            /* 0x00488f48 */
s32          g_inMainLoop;                      /* 0x00488f30 */
static u8    s_powerOffStack[0x2000];           /* 0x00486f30 */

/* USBD.IRX's arguments, each NUL-ended */
static const char kUsbdArgs[] = "hub=1\0dev=11\0ed=32\0gtd=64\0itd=64\0ioreq=128";

int   Timer0Handler(int cause);

/* 0x00155ff0 (128 B) the power-off thread: at each request, the files
   closed, the DEV9 off, then the console */
void PowerOffThread(void *arg)
{
    s32 sid = (s32)arg;
    int stat;

    for (;;) {
        WaitSema(sid);
        scePrintf("power off request has come.\n");
        EzNetCtl_DownInterface(0);
        while (sceDevctl("dev9x:", 0x4402, NULL, 0, NULL, 0) < 0)
            ;
        while (!sceCdPowerOff(&stat) || stat != 0)
            ;
    }
}

/* 0x00156070 (8 B) the CD's power-off callback (a tail call) */
void PowerOffHandler(void *arg)
{
    iSignalSema((s32)arg);
}

/* 0x00156080 (160 B) the power-off thread started and hooked to the CD */
void PreparePowerOff(void)
{
    ThreadParam tp;
    SemaParam sp;
    int sid, tid;

    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    sid = CreateSema(&sp);
    ChangeThreadPriority(GetThreadId(), 2);
    tp.stackSize = sizeof(s_powerOffStack);
    tp.gpReg = _gp;
    tp.entry = PowerOffThread;
    tp.stack = s_powerOffStack;
    tp.initPriority = 1;
    tid = CreateThread(&tp);
    StartThread(tid, (void *)sid);
    sceCdPOffCallback(PowerOffHandler, (void *)sid);
}

/* 0x00156120 (240 B) the IOP modules: the pads', memory cards',
   multitap's and sound's, the USB keyboard's, the DEV9's */
void LoadModules(void)
{
    int result;

    LoadModule("SIO2MAN.IRX");
    LoadModule("PADMAN.IRX");
    LoadModule("MCMAN.IRX");
    LoadModule("MCSERV.IRX");
    LoadModule("MTAPMAN.IRX");
    LoadModule("LIBSD.IRX");
    GS_BGCOLOR = 0;
    scePrintf("\n*****************************************************\n");
    scePrintf(" Initializing USB Keyboard interface\n");
    scePrintf("*****************************************************\n");
    LoadModuleArgs("USBD.IRX", sizeof(kUsbdArgs), kUsbdArgs, NULL);
    LoadModule("KEYBD.IRX");
    scePrintf("\n*****************************************************\n");
    scePrintf(" Initializing DEV9 interface\n");
    scePrintf("*****************************************************\n");
    LoadModuleArgs("DEV9.IRX", 0, NULL, &result);
}

/* 0x00156210 (896 B) */
int main(int argc, char **argv)
{
    char path[0x104];
    char error[0x100];
    int type;

    Mem_Init();
    Runtime_InitStatics();
    scePrintf("\n\n------\nEnter executable\n------\n\n");
    g_argc = argc;
    g_argv = argv;

    /* timer 0: an interrupt each period (the ms clock); timer 1 free */
    AddIntcHandler(INTC_TIM0, Timer0Handler, 0);
    EnableIntc(INTC_TIM0);
    T0_MODE = 0xc00;
    T0_COMP = TIMER0_PERIOD;
    T0_COUNT = 0;
    T0_MODE = 0;
    T0_MODE |= T_MODE_BUSCLK_256;
    T0_MODE |= T_MODE_CUE;
    T0_MODE |= T_MODE_CMPE;
    T1_MODE = 0;
    T1_MODE |= T_MODE_BUSCLK_256;
    T1_MODE |= T_MODE_CUE;
    T1_MODE |= T_MODE_OVFE;

    /* the IOP rebooted with the game's image */
    sceSifInitRpc(0);
    sceCdInit(0);
    snprintf(path, 0x104, "cdrom0:\\%s;1", "IOPRP255.IMG");
    while (!sceSifRebootIop(path))
        ;
    while (!sceSifSyncIop())
        ;
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceCdInit(0);
    type = sceCdGetDiskType();
    switch (type) {
    case 0x14:
        sceCdMmode(2);
        break;
    case 0x12:
        sceCdMmode(1);
        break;
    case 0x13:
        sceCdMmode(1);
        break;
    }
    sceFsReset();
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceGsSyncV(0);
    LoadModules();
    sceSifInitIopHeap();

    /* the pads and the multitap */
    scePadInit(0);
    sceMtapInit();
    sceMtapPortOpen(0);
    sceMtapPortOpen(1);
    sceMtapPortOpen(2);
    sceMtapPortOpen(3);
    sceMtapGetConnection(0);
    sceMtapGetConnection(1);
    PSXPadHub_Update(g_padHub, 1.0f);
    sceMcInit();

    /* the GS and the devices */
    sceGsResetGraph(0, 1, 2, 1);
    sceGsResetPath();
    sceDmaReset(1);
    sceVpu0Reset();
    sceDev_003501e0();
    sceDev_00350690();
    sceDevVif1Reset();
    sceIpuInit();
    IPU_CTRL = 0x40000000;
    PreparePowerOff();

    /* the game */
    if (!GAME_CALL(GAME_SLOT_STARTUP))
        exit(0);
    error[0] = '\0';
    if (!PSXGame_Initialize((PSXGame *)g_gameConfig, error))
        exit(-1);
    g_inMainLoop = 1;
    while (GAME_CALL(GAME_SLOT_FRAME))
        ;
    GAME_CALL(GAME_SLOT_SHUTDOWN);
    Runtime_DestroyStatics();
    return 1;
}

/* 0x00156590 (88 B) timer 0's interrupt: the count wrapped, the
   overflow counted, the compare flag cleared */
int Timer0Handler(int cause)
{
    T0_COUNT = T0_COUNT % TIMER0_PERIOD;
    g_timer0Overflows++;
    T0_MODE |= T_MODE_EQUF;
    EE_SYNC_ENABLE_INTERRUPTS();
    return 0;
}
