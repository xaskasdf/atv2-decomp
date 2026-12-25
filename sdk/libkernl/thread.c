// cc: 2.9+2.96 -O2 -G0
/* The helper thread of libkernl. Some thread calls do nothing useful from an interrupt handler when the thread they are
   given is the one that runs: the handler queues the request and a thread of the highest priority carries it out. */
#include "../include/kernel.h"

enum { REQ_WAKEUP, REQ_ROTATE, REQ_SUSPEND };

struct Request {
    u_char kind;
    u_char arg;             /* a thread, or a priority */
};

struct RequestQueue {
    int read;
    int write;
    struct Request r[512];
};

extern int s_topThread; /* 0x00410ad8 */
char s_topStack[1024]; /* 0x004fda00 */
int s_topSema; /* 0x004fde00 */
struct RequestQueue s_queue; /* 0x004fde08 */
extern char _gp[]; /* 0x00468ef0 */

/* the calling thread's identifier, from an interrupt handler (system call -47) */
static __inline__ int iGetThreadId(void) SYSCALL_INLINE(int, -47);

/* 0x0035aea0 (216 B) the thread: one request for each signal */
void topThread(struct RequestQueue *q)
{
    for (;;) {
        int i;

        WaitSema(s_topSema);
        i = q->read & 0x1ff;
        q->read = i + 1;
        switch (q->r[i].kind) {
        case REQ_WAKEUP:
            WakeupThread(q->r[i].arg);
            break;
        case REQ_ROTATE:
            RotateThreadReadyQueue(q->r[i].arg);
            break;
        case REQ_SUSPEND:
            SuspendThread(q->r[i].arg);
            break;
        default:
            kprintf("## internel error in libkernl.a!\n");
            break;
        }
    }
}

/* 0x0035af78 (216 B) make the queue and the thread, and put the caller just below it */
int InitThread(void)
{
    struct ThreadParam t;
    struct SemaParam s;

    if (s_topThread > 0)
        return -1;
    s.maxCount = 255;
    s.initCount = 0;
    s_topSema = CreateSema(&s);
    if (s_topSema < 0)
        return -1;
    t.entry = topThread;
    t.stack = s_topStack;
    t.stackSize = 1024;
    t.gpReg = _gp;
    t.initPriority = 0;
    s_topThread = CreateThread(&t);
    if (s_topThread < 0) {
        DeleteSema(s_topSema);
        return -1;
    }
    s_queue.write = s_queue.read = 0;
    _StartThread(s_topThread, &s_queue);
    ChangeThreadPriority(GetThreadId(), 1);
    return s_topThread;
}

/* 0x0035b050 (152 B) wake a thread up from an interrupt handler */
int iWakeupThread(int id)
{
    int i, me = iGetThreadId();

    if (me != id)
        return _iWakeupThread(id);
    if ((unsigned int)me >= 256 || s_topThread == 0)
        return -1;
    i = s_queue.write & 0x1ff;
    s_queue.write = i + 1;
    s_queue.r[i].kind = REQ_WAKEUP;
    s_queue.r[i].arg = me;
    iSignalSema(s_topSema);
    return me;
}

/* 0x0035b0e8 (128 B) rotate a priority's queue from an interrupt handler */
int iRotateThreadReadyQueue(int prio)
{
    int i;

    if ((unsigned int)prio >= 128 || s_topThread == 0)
        return -1;
    i = s_queue.write & 0x1ff;
    s_queue.write = i + 1;
    s_queue.r[i].kind = REQ_ROTATE;
    s_queue.r[i].arg = prio;
    iSignalSema(s_topSema);
    return prio;
}

/* 0x0035b168 (152 B) suspend a thread from an interrupt handler */
int iSuspendThread(int id)
{
    int i, me = iGetThreadId();

    if (me != id)
        return _iSuspendThread(id);
    if ((unsigned int)me >= 256 || s_topThread == 0)
        return -1;
    i = s_queue.write & 0x1ff;
    s_queue.write = i + 1;
    s_queue.r[i].kind = REQ_SUSPEND;
    s_queue.r[i].arg = me;
    iSignalSema(s_topSema);
    return me;
}
