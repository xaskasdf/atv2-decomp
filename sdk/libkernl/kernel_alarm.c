// cc: 2.9+2.96 -O2 -G0
/* image: 0x80076000 at 0x004119e0, s_alarmCode, 1856 bytes */
/* A program of the kernel: libkernl's InitAlarm copies it to 0x80076000: alarms by timer 3, up to 64 (system calls 252 to 255,
   and 300 for the interrupt). */
#include "../include/hw.h"

typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;

struct SyscallEntry {
    int number;
    void *fn;
};

typedef void (*AlarmFn)(int id, u_short time, void *arg);

struct Alarm {
    u_short time;                       /* when: a value of the counter */
    u_short start;                      /* when it was asked for */
    int id;
    AlarmFn fn;
    void *arg;
    int gp;                             /* the global pointer of who asked for it */
};

#define MAX_ALARMS 64
#define T3_COUNT  (*(volatile u_int *)0xb0001800)
#define T3_MODE   (*(volatile u_int *)0xb0001810)
#define T3_COMP   (*(volatile u_int *)0xb0001820)
#define INTC_STAT (*(volatile u_int *)0x1000f000)

extern int k_nAlarms; /* 0x80076700 */
extern u_long k_alarmIds; /* 0x80076708 one bit for each number in use */
extern struct SyscallEntry k_alarmCalls[]; /* 0x80076710 */
extern struct Alarm k_alarms[]; /* 0x80076740 the next one first */
extern int k_savedRa; /* 0x80076c40 */
extern int k_savedSp; /* 0x80076c50 */

void SetCompare(int time);
void CallUser(void *program, AlarmFn fn, int id, int time, void *arg);

/* 0x80076000 (56 B) where the routine for a system call is */
void *GetEntryAddress(int number)
{
    int i;

    for (i = 0; (u_int)i < 6; i++)
        if (number == k_alarmCalls[i].number)
            return k_alarmCalls[i].fn;
    return 0;
}

/* 0x80076038 (32 B) `time`, or after the counter starts again if it is before `now` */
int After(int now, int time)
{
    if (time < now)
        return time | 0x10000;
    return time;
}

/* 0x80076058 (264 B) make room for an alarm; its place */
int InsertAlarm(int now, int time)
{
    int i, j;

    for (i = 0; i < k_nAlarms; i++) {
        if (time < After(now, k_alarms[i].time)) {
            for (j = k_nAlarms - 1; j >= i; j--)
                k_alarms[j + 1] = k_alarms[j];
            break;
        }
    }
    return i;
}

static __inline__ int newId(void)
{
    int i;

    for (i = 0; i < MAX_ALARMS; i++) {
        if (((k_alarmIds >> i) & 1) == 0) {
            k_alarmIds |= 1L << i;
            return i;
        }
    }
    return -1;
}

/* 0x80076160 (320 B) `ticks` from now; the number of the alarm, or -1 */
int SetAlarm(int ticks, AlarmFn fn, void *arg)
{
    int now;
    int id, i;
    int userGp;

    ticks &= 0xffff;
    now = T3_COUNT;
    ticks += now;

    if (k_nAlarms >= MAX_ALARMS)
        return -1;
    id = newId();
    if (id < 0)
        return id;
    userGp = global_pointer();
    i = InsertAlarm(now, ticks);
    k_alarms[i].time = ticks;
    k_alarms[i].start = now;
    k_alarms[i].id = id;
    k_alarms[i].fn = fn;
    k_alarms[i].arg = arg;
    k_alarms[i].gp = userGp;
    k_nAlarms++;
    SetCompare(k_alarms[0].time);
    return k_alarms[i].id;
}

/* 0x800762a0 (416 B) the time which was left, or -1 */
int ReleaseAlarm(int id)
{
    int i, j, start;
    int left = -1;

    if (k_nAlarms > 0) {
    for (i = 0; i < k_nAlarms; i++) {
        if (id == k_alarms[i].id) {
            if (k_alarms[i].time == T3_COMP && (INTC_STAT & 0x1000))
                return -1;                              /* too late */
            start = k_alarms[i].start;
            for (j = i; j < k_nAlarms - 1; j++)
                k_alarms[j] = k_alarms[j + 1];
            k_nAlarms--;
            k_alarmIds &= ~(1L << id);
            if (i == 0)
                SetCompare(k_alarms[0].time);
            if (k_nAlarms == 0)
                T3_MODE = 0x83;
            left = After(start, T3_COUNT) - start;
            break;
        }
    }
    }
    sync_memory();
    return left;
}

/* 0x80076440 (32 B) */
int iSetAlarm(u_short ticks, AlarmFn fn, void *arg)
{
    int id = SetAlarm(ticks, fn, arg);

    sync_memory();
    return id;
}

/* 0x80076460 (40 B) */
void SetCompare(int time)
{
    T3_COMP = time;
    sync_memory();
    T3_MODE = 0x583;
}

/* 0x80076488 (480 B) the interrupt: every alarm whose time has come */
void AlarmHandler(void)
{
    struct Alarm a;
    int kernelGp;
    int i;

    for (i = 0; i < k_nAlarms; i++) {
        if (k_alarms[0].time != k_alarms[i].time) {
            SetCompare(k_alarms[i].time);
            break;
        }
    }
    do {
        a = k_alarms[0];
        k_nAlarms--;
        for (i = 0; i < k_nAlarms; i++)
            k_alarms[i] = k_alarms[i + 1];
        kernelGp = global_pointer();
        set_global_pointer(a.gp);
        k_alarmIds &= ~(1L << a.id);
        CallUser((void *)0x82000, a.fn, a.id, a.time, a.arg);
        set_global_pointer(kernelGp);
    } while (k_nAlarms > 0 && a.time == k_alarms[0].time);
    if (k_nAlarms > 0)
        SetCompare(k_alarms[0].time);
    else
        T3_MODE = 0x483;
    sync_memory();
    interrupts_on();
}

/* 0x80076680 (64 B) asm: go to the user's mode at `program` with the other arguments; ReturnFromUser returns from here.
   Tried as C: with every register as a variable of the file and the operations of hw.h, 14 of the 16 words are equal; the compiler ends each function with `jr ra`, the original has none after `eret` */
void CallUser(void *program, AlarmFn fn, int id, int time, void *arg);
#include "kernel_alarm_asm.h"

/* From here on these are the registers themselves: ReturnFromUser has no caller of its own to keep them for. */
FILE_REGISTER(int, at, 1);
FILE_REGISTER(int, k0, 26);
FILE_REGISTER(int, sp, 29);
FILE_REGISTER(int, ra, 31);
#define KERNEL_HIGH 0x80070000          /* the upper half of the program's addresses, in k0; */
#define SAVED_RA (*(volatile int *)(k0 + 0x6c40))       /* k_savedRa and */
#define SAVED_SP (*(volatile int *)(k0 + 0x6c50))       /* k_savedSp by way of it: no other register is free */

/* 0x800766c0 (40 B) instruction by instruction: system call 8: back in the kernel. CallUser saved its return address and stack pointer: with them this
   returns to the caller of CallUser */
void ReturnFromUser(void)
{
    get_cop0_status(at);
    k0 = ~0x1b;                         /* interrupts off, no exception or error level, kernel mode */
    at &= k0;
    set_cop0_status(at);
    sync_pipeline();
    k0 = KERNEL_HIGH;
    ra = SAVED_RA;
    forget(k0);
    k0 = KERNEL_HIGH;
    sp = SAVED_SP;
}

int k_nAlarms = 0; /* 0x80076700 */
u_long k_alarmIds = 0; /* 0x80076708 */
struct SyscallEntry k_alarmCalls[6] = {
    { 252, iSetAlarm },
    { 254, iSetAlarm },
    { 253, ReleaseAlarm },
    { 255, ReleaseAlarm },
    { 300, AlarmHandler },
    { 8, ReturnFromUser },
}; /* 0x80076710 */
