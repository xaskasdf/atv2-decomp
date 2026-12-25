// cc: 2.9+2.96 -O2 -G0
/* image: 0x80074000 at 0x00411218, s_execCode, 1960 bytes */
/* A program of the kernel: libkernl's InitExecPS2 copies it to 0x80074000 when the kernel is too old to keep all of the console's
   configuration (system calls 74, 75, 110, 111), and with it another ExecPS2. */
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;

struct SyscallEntry {
    int number;
    void *fn;
};

struct OsdConfig {
    u_int spdifMode : 1;
    u_int screenType : 2;
    u_int videoOutput : 1;
    u_int japLanguage : 1;
    u_int ps1drvConfig : 8;
    u_int version : 3;
    u_int languageAndZone : 16;
};

/* what the I/O processor keeps of the console's settings */
struct BootConfig {
    u_int f0 : 6;
    u_int version : 3;
    u_int f9 : 23;
    u_int f32 : 8;
    u_int f40 : 1;
    u_int f41 : 1;
    u_int f42 : 2;
    u_int config2 : 4;
    u_int f48 : 16;
    u_char rest[32];
} __attribute__((aligned(8)));

struct Thread {                         /* 76 bytes */
    int next;
    int prev;
    int status;
    void *entry;
    void *stack;
    void *gp;
    short currentPriority;
    short initPriority;
    int waitType;
    int waitId;
    int wakeupCount;
    int attr;
    int option;
    void *entry2;
    int argc;
    char *argStrings;
    void *initialStack;
    int stackSize;
    void *root;
    void *heapBase;
};

/* Data and routines of the kernel itself, whose code is not in this program: the names say what they are used for here.
   k_setGsCrt and k_resetEE are known by their arguments (those of SetGsCrt and ResetEE); the steps only by their order. */
extern struct BootConfig k_bootConfig; /* 0x80074700 */
extern int *k_currentThread; /* 0x80074728 */
extern int *k_argCursor; /* 0x8007472c */
extern int (*k_cancelWakeupThread)(int id); /* 0x80074730 */
extern int (*k_changeThreadPriority)(int id, int priority); /* 0x80074734 */
extern int (*k_endStep2)(void); /* 0x80074738 */
extern int (*k_endStep1)(void); /* 0x8007473c */
extern int (*k_deleteThread)(int id); /* 0x80074740 */
extern int (*k_terminateThread)(int id); /* 0x80074744 */
extern struct Thread *k_threads; /* 0x80074748 */
extern void (*k_resetStep1)(int mask); /* 0x8007474c */
extern void (*k_resetStep2)(void); /* 0x80074750 */
extern void (*k_resetStep3)(void); /* 0x80074754 */
extern void (*k_resetStep4)(void); /* 0x80074758 */
extern void (*k_resetEE)(int mask); /* 0x8007475c */
extern void (*k_resetStep0)(void); /* 0x80074760 */
extern void (*k_setGsCrt)(int interlace, int mode, int field); /* 0x80074764 */
extern void (*k_flushDCache)(void); /* 0x80074768 */
extern void (*k_flushICache)(void); /* 0x8007476c */
extern char *(*k_saveArg)(char *to, char *from); /* 0x80074770 */
extern char *k_unusedPointer; /* 0x80074774 */
extern char *k_argStrings; /* 0x80074778 */
extern struct SyscallEntry k_execCalls[]; /* 0x80074780 */
extern struct OsdConfig k_osdConfig; /* 0x800747a8 */
extern u_char k_osdConfig2[128]; /* 0x800747b0 */

/* the memory of the I/O processor, and the pointer to the settings in it */
#define IOP_MEMORY 0xbc000000
#define IOP_BOOT_CONFIG ((u_char **)(IOP_MEMORY + 0x3c0))

void ReadBootConfig(struct BootConfig *c, int size);
void ResetHardware(void);

/* 0x80074000 (136 B) where the routine for a system call is */
int GetEntryAddress(int number)
{
    int i;

    ReadBootConfig(&k_bootConfig, 38);
    for (i = 0; (u_int)i < 5; i++) {
        if (number == k_execCalls[i].number) {
            if (number == 0xffffc402)           /* no system call: the instruction jal to it, for the kernel's own code */
                return (((u_int)k_execCalls[i].fn >> 2) & 0x3ffffff) | 0x0c000000;
            return (int)k_execCalls[i].fn;
        }
    }
    return 0;
}

/* 0x80074088 (176 B) */
void GetOsdConfigParam(struct OsdConfig *c)
{
    c->spdifMode = k_osdConfig.spdifMode;
    c->screenType = k_osdConfig.screenType;
    c->videoOutput = k_osdConfig.videoOutput;
    c->japLanguage = k_osdConfig.japLanguage;
    c->ps1drvConfig = k_osdConfig.ps1drvConfig;
    c->version = k_osdConfig.version;
    c->languageAndZone = k_osdConfig.languageAndZone;
}

/* 0x80074138 (176 B) */
void SetOsdConfigParam(struct OsdConfig *c)
{
    k_osdConfig.spdifMode = c->spdifMode;
    k_osdConfig.screenType = c->screenType;
    k_osdConfig.videoOutput = c->videoOutput;
    k_osdConfig.japLanguage = c->japLanguage;
    k_osdConfig.ps1drvConfig = c->ps1drvConfig;
    k_osdConfig.version = c->version;
    k_osdConfig.languageAndZone = c->languageAndZone;
}

/* 0x800741e8 (192 B) */
void ReadBootConfig(struct BootConfig *c, int size)
{
    u_char *from = *IOP_BOOT_CONFIG;
    u_char *to;
    int i;

    if (from != 0) {
        from += IOP_MEMORY;
        from += 15;
        to = (u_char *)&k_bootConfig;
        for (i = 0; i < 38; i++)
            to[i] = from[i];
    }
    if (k_bootConfig.version == 0) {
        k_bootConfig.f40 = 0;
        k_bootConfig.f42 = 0;
        k_bootConfig.config2 = 0;
    }
}

/* 0x800742a8 (168 B) */
int GetOsdConfigParam2(u_char *to, u_int size, u_int offset)
{
    int i, j;

    if (size + offset > 128) {
        if (offset < 128) {
            size = 128 - offset;
        } else {
            offset = 128;
            size = 0;
        }
    }
    for (i = offset, j = 0; i < size + offset; i++, j++)
        to[j] = k_osdConfig2[i];
    if (k_bootConfig.version == 0)
        return 0;
    return k_bootConfig.config2;
}

/* 0x80074350 (120 B) */
void SetOsdConfigParam2(u_char *from, u_int size, u_int offset)
{
    int i, j;

    if (size + offset > 128) {
        if (offset < 128) {
            size = 128 - offset;
        } else {
            offset = 128;
            size = 0;
        }
    }
    for (i = offset, j = 0; i < size + offset; i++, j++)
        k_osdConfig2[i] = from[j];
}

#define INTC_STAT (*(volatile u_int *)0x1000f000)

/* 0x800743c8 (208 B) at the start of a frame, everything as after a reset */
void ResetHardware(void)
{
    INTC_STAT = 4;
    while ((INTC_STAT & 4) == 0)
        ;
    INTC_STAT = 4;
    k_resetStep0();
    k_setGsCrt(1, 2, 1);
    k_resetStep1(0xdffd);
    k_resetStep2();
    k_resetEE(0x7f);
    k_resetStep3();
    k_resetStep4();
}

/* 0x80074498 (488 B) the current thread becomes the new program's; all the others go */
void *kExecPS2(void *entry, void *gp, int argc, char **argv)
{
    int me = *k_currentThread;
    int i;
    struct Thread *th;
    char *p;

    k_cancelWakeupThread(me);
    k_changeThreadPriority(me, 0);
    for (i = 1; i < 256; i++) {
        if (k_threads[i].status == 0 || i == me)
            continue;
        if (k_threads[i].status == 16) {
            k_deleteThread(i);
        } else {
            k_terminateThread(i);
            k_deleteThread(i);
        }
    }
    k_endStep1();
    k_endStep2();
    *k_argCursor = 0;
    ResetHardware();
    p = k_argStrings;
    for (i = 0; i < argc; i++)
        p = k_saveArg(p, argv[i]);
    th = (struct Thread *)(me * sizeof(struct Thread) + (int)k_threads);
    th->argStrings = k_argStrings;
    th->gp = gp;
    th->argc = argc;
    th->entry = entry;
    th->entry2 = entry;
    th->currentPriority = 0;
    th->wakeupCount = 0;
    th->waitType = 0;
    th->waitId = 0;
    th->initPriority = 0;
    k_flushICache();
    k_flushDCache();
    return entry;
}

/* 0x80074700: no settings read yet. (The 38 bytes end before the first pointer.) */
struct BootConfig k_bootConfig = { 0, 1 }; /* 0x80074700 */

/* the kernel's own variables and routines */
int *k_currentThread = (void *)0x800125ec; /* 0x80074728 */
int *k_argCursor = (void *)0x800125f4; /* 0x8007472c */
int (*k_cancelWakeupThread)(int id) = (void *)0x80004970; /* 0x80074730 */
int (*k_changeThreadPriority)(int id, int priority) = (void *)0x80004288; /* 0x80074734 */
int (*k_endStep2)(void) = (void *)0x800021b0; /* 0x80074738 */
int (*k_endStep1)(void) = (void *)0x80004e68; /* 0x8007473c */
int (*k_deleteThread)(int id) = (void *)0x80003f00; /* 0x80074740 */
int (*k_terminateThread)(int id) = (void *)0x80003e00; /* 0x80074744 */
struct Thread *k_threads = (void *)0x80017400; /* 0x80074748 */
void (*k_resetStep1)(int mask) = (void *)0x8000b8d0; /* 0x8007474c */
void (*k_resetStep2)(void) = (void *)0x8000b900; /* 0x80074750 */
void (*k_resetStep3)(void) = (void *)0x8000b7a8; /* 0x80074754 */
void (*k_resetStep4)(void) = (void *)0x8000b840; /* 0x80074758 */
void (*k_resetEE)(int mask) = (void *)0x8000ad68; /* 0x8007475c */
void (*k_resetStep0)(void) = (void *)0x8000aa60; /* 0x80074760 */
void (*k_setGsCrt)(int interlace, int mode, int field) = (void *)0x8000a060; /* 0x80074764 */
void (*k_flushDCache)(void) = (void *)0x80002a80; /* 0x80074768 */
void (*k_flushICache)(void) = (void *)0x80002ac0; /* 0x8007476c */
char *(*k_saveArg)(char *to, char *from) = (void *)0x80005560; /* 0x80074770 */
char *k_unusedPointer = (void *)0x80012600; /* 0x80074774 */
char *k_argStrings = (void *)0x80012608; /* 0x80074778 */

struct SyscallEntry k_execCalls[5] = {
    { 74, SetOsdConfigParam },
    { 75, GetOsdConfigParam },
    { 110, SetOsdConfigParam2 },
    { 111, GetOsdConfigParam2 },
    { (int)0xffffc402, kExecPS2 },
}; /* 0x80074780 */
