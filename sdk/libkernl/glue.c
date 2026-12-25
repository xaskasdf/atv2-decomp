// cc: 2.9+2.96 -O2 -G0
/* The system layer under newlib: console input and output, the heap, and the calls which have nothing to do here. */
#include "../include/kernel.h"
#include "../include/hw.h"

#define EIO    5
#define ENOMEM 12

struct stat {
    short st_dev;
    unsigned short st_ino;
    unsigned int st_mode;
    int st_rest[16];
    long st_blocks;
};

extern int *__errno(void); /* 0x0036abc8 */
extern void Exit(int code); /* 0x00363450 */
extern int s_ttyReady; /* 0x00410ad0 */
extern char *s_heapEnd; /* 0x00410ad4 */

/* 0x0035a620 (16 B) forget that the console is open */
void _resetTty(void)
{
    s_ttyReady = 0;
}

/* 0x0035a768 (128 B) only standard output and error exist */
int _write(int fd, const void *buf, u_int n)
{
    if (fd == 1 || fd == 2) {
        if (s_ttyReady == 0) {
            if (sceTtyInit() == 0)
                return -1;
            s_ttyReady = 1;
        }
        return sceTtyWrite(buf, n);
    }
    return -1;
}

/* 0x0035a7e8 (120 B) only standard input exists */
int _read(int fd, void *buf, u_int n)
{
    if (fd == 0) {
        if (s_ttyReady == 0) {
            if (sceTtyInit() == 0)
                return -1;
            s_ttyReady = 1;
        }
        return sceTtyRead(buf, n);
    }
    return -1;
}

/* 0x0035a860 (40 B) not available */
int _open(void)
{
    *__errno() = EIO;
    return -1;
}

/* 0x0035a888 (8 B) not available */
int _close(int fd)
{
    return -1;
}

/* 0x0035a890 (8 B) not available */
int _link(void)
{
    return -1;
}

/* 0x0035a898 (8 B) not available */
int _lseek(void)
{
    return -1;
}

/* disable interrupts, and wait until they are; were they enabled? */
static __inline__ int intrOff(void)
{
    unsigned int on, v;

    on = cop0_status();
    on &= SR_EIE;
    if (on) {
        do {
            interrupts_off();
            sync_pipeline();
            v = cop0_status();
        } while (v & SR_EIE);
    }
    return on;
}

/* 0x0035a8a0 (176 B) move the end of the heap */
void *_sbrk(u_int n)
{
    char *end;
    int on = intrOff();

    end = s_heapEnd + n;
    if ((unsigned int)EndOfHeap() < (unsigned int)end) {
        *__errno() = ENOMEM;
        if (on)
            interrupts_on();
        return (void *)-1;
    }
    {
        char *old = s_heapEnd;
        s_heapEnd = end;
        if (on)
            interrupts_on();
        return old;
    }
}

/* 0x0035a950 (8 B) every descriptor is a terminal */
int _isatty(int fd)
{
    return 1;
}

/* 0x0035a958 (24 B) every descriptor is a character device */
int _fstat(int fd, struct stat *st)
{
    st->st_mode = 0x2000;
    st->st_blocks = 0;
    return 0;
}

/* 0x0035a970 (8 B) there is one process */
int _getpid(void)
{
    return 1;
}

/* 0x0035a978 (40 B) killing it ends the program */
int _kill(int pid, int sig)
{
    if (pid == 1)
        Exit(sig);
    return 0;
}

/* 0x0035a9a0 (40 B) not available */
int _stat(void)
{
    *__errno() = EIO;
    return -1;
}

/* 0x0035a9c8 (40 B) not available */
int _unlink(void)
{
    *__errno() = EIO;
    return -1;
}
