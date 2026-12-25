// cc: 2.96 -O2 -G0 -fdata-sections
/* libkernl */
#include "../include/kernel.h"
typedef void (*PutFn)(int c);
extern char _end[]; /* 0x00525900 */
extern int kCopy(int *dst, int *src, u_int size); /* 0x00362660 */
extern void _kExitTLBHandler(void); /* 0x00362bc0 */
extern int kCopyTable(int *dst, int *src, u_int size); /* 0x00362e98 */
extern u_int *kFindAddress(u_int *p, u_int *end, u_int value); /* 0x00362ed0 */
extern int kCopyExec(int *dst, int *src, u_int size); /* 0x003630c8 */
extern int kCopyBytes(u_char *dst, u_char *src, u_int size); /* 0x00363238 */
extern int kCopyAlarm(int *dst, int *src, u_int size); /* 0x003634e8 */

/* its last four characters are the version which the modules of the I/O processor must have */
char s_libName[16] = "PsIIlibkernl2550"; /* 0x00410ac0 */
int s_ttyReady = 0; /* 0x00410ad0 */
char *s_heapEnd = _end; /* 0x00410ad4 */
int s_topThread = 0; /* 0x00410ad8 */
int s_col = 0; /* 0x00410ae0 */
PutFn s_putchar = serialPutchar; /* 0x00410ae4 */
int s_cmdInit = 0; /* 0x00410ae8 */
int s_rpcInit = 0; /* 0x00410af0 */
int s_async[32] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
}; /* 0x00410af8 */
int s_answer = 0; /* 0x00410b78 */
int s_fsInit = 0; /* 0x00410b7c */
int s_twoAnswers = 0; /* 0x00410b80 */
int s_fsSema = -1; /* 0x00410b84 */
int s_iobSema = -1; /* 0x00410b88 */
int s_asyncSema = -1; /* 0x00410b8c */
char *s_anyRev = "...."; /* 0x00410b90 */
int s_heapReady = -1; /* 0x00410b98 */
int s_lfReady = -1; /* 0x00410ba0 */
const char s_lfAnyRevText[5] = "...."; /* 0x004487c0 loadfile.c has its own copy */
char *s_lfAnyRev = (char *)s_lfAnyRevText; /* 0x00410ba4 */
/* s_tlbCode: the program of kernel_tlb.c */
void *s_tlbHandler = 0; /* 0x00410ed8 */
void *s_debugHandlers[16] = { 0 }; /* 0x00410ee0 */
char *s_kernelArg = 0; /* 0x00410f20 */
/* system call 90 copies to the kernel and 91 is the first routine of kernel_tlb.c: it tells where the others are */
struct SyscallEntry s_tlbCalls[8] = {
    { 90, kCopy },
    { 91, (void *)0x80075000 },
    { 84, _kExitTLBHandler },
    { 85, 0 },
    { 86, 0 },
    { 87, 0 },
    { 88, 0 },
    { 89, 0 },
}; /* 0x00410f28 */
/* page mask, address, and the two pages (frame, cache mode, valid, dirty): the scratchpad and the registers */
struct TlbEntry s_kernelTlb[13] = {
    { 0x00000000, 0x70000000, 0x80000007, 0x00000007 },
    { 0x00006000, 0xffff8000, 0x00001e1f, 0x00001f1f },
    { 0x00000000, 0x10000000, 0x00400017, 0x00400053 },
    { 0x00000000, 0x10002000, 0x00400097, 0x004000d7 },
    { 0x00000000, 0x10004000, 0x00400117, 0x00400157 },
    { 0x00000000, 0x10006000, 0x00400197, 0x004001d7 },
    { 0x00000000, 0x10008000, 0x00400217, 0x00400257 },
    { 0x00000000, 0x1000a000, 0x00400297, 0x004002d7 },
    { 0x00000000, 0x1000c000, 0x00400313, 0x00400357 },
    { 0x00000000, 0x1000e000, 0x00400397, 0x004003d7 },
    { 0x0001e000, 0x11000000, 0x00440017, 0x00440415 },
    { 0x0001e000, 0x12000000, 0x00480017, 0x00480415 },
    { 0x01ffe000, 0x1e000000, 0x00780017, 0x007c0017 },
}; /* 0x00410f68 */
/* memory: cached, uncached at 0x20000000 */
struct TlbEntry s_defaultTlb[18] = {
    { 0x0007e000, 0x00080000, 0x0000201f, 0x0000301f },
    { 0x0007e000, 0x00100000, 0x0000401f, 0x0000501f },
    { 0x0007e000, 0x00180000, 0x0000601f, 0x0000701f },
    { 0x001fe000, 0x00200000, 0x0000801f, 0x0000c01f },
    { 0x001fe000, 0x00400000, 0x0001001f, 0x0001401f },
    { 0x001fe000, 0x00600000, 0x0001801f, 0x0001c01f },
    { 0x007fe000, 0x00800000, 0x0002001f, 0x0003001f },
    { 0x007fe000, 0x01000000, 0x0004001f, 0x0005001f },
    { 0x007fe000, 0x01800000, 0x0006001f, 0x0007001f },
    { 0x0007e000, 0x20080000, 0x00002017, 0x00003017 },
    { 0x0007e000, 0x20100000, 0x00004017, 0x00005017 },
    { 0x0007e000, 0x20180000, 0x00006017, 0x00007017 },
    { 0x001fe000, 0x20200000, 0x00008017, 0x0000c017 },
    { 0x001fe000, 0x20400000, 0x00010017, 0x00014017 },
    { 0x001fe000, 0x20600000, 0x00018017, 0x0001c017 },
    { 0x007fe000, 0x20800000, 0x00020017, 0x00030017 },
    { 0x007fe000, 0x21000000, 0x00040017, 0x00050017 },
    { 0x007fe000, 0x21800000, 0x00060017, 0x00070017 },
}; /* 0x00411038 */
/* memory: uncached accelerated at 0x30000000 */
struct TlbEntry s_extendedTlb[8] = {
    { 0x0007e000, 0x30100000, 0x0000403f, 0x0000503f },
    { 0x0007e000, 0x30180000, 0x0000603f, 0x0000703f },
    { 0x001fe000, 0x30200000, 0x0000803f, 0x0000c03f },
    { 0x001fe000, 0x30400000, 0x0001003f, 0x0001403f },
    { 0x001fe000, 0x30600000, 0x0001803f, 0x0001c03f },
    { 0x007fe000, 0x30800000, 0x0002003f, 0x0003003f },
    { 0x007fe000, 0x31000000, 0x0004003f, 0x0005003f },
    { 0x007fe000, 0x31800000, 0x0006003f, 0x0007003f },
}; /* 0x00411158 */
struct TlbInfo s_tlb = { 13, 18, 8, 0, s_kernelTlb, s_defaultTlb, s_extendedTlb }; /* 0x004111d8 */
u_int s_syscallTable = 0; /* 0x004111f8 */
struct SyscallEntry s_tableCalls[2] = {
    { 131, kFindAddress },
    { 90, kCopyTable },
}; /* 0x00411200 */
int __malloc_sema = 0; /* 0x00411210 */
int s_threadSema = 0; /* 0x00411214 */
/* s_execCode: the program of kernel_exec.c */
/* the last one is no system call: with that number the kernel writes a jump of its own code */
struct SyscallEntry s_execCalls[3] = {
    { 90, kCopyExec },
    { 91, (void *)0x80074000 },
    { (int)0xffffc402, 0 },
}; /* 0x004119c0 */
struct SyscallEntry s_argCall = { 90, kCopyBytes }; /* 0x004119d8 */
/* s_alarmCode: the program of kernel_alarm.c */
/* s_alarmCode2: the program of kernel_alarm2.c */
struct SyscallEntry s_alarmCalls[8] = {
    { 90, kCopyAlarm },
    { 91, (void *)0x80076000 },
    { 252, 0 },
    { 254, 0 },
    { 253, 0 },
    { 255, 0 },
    { 300, 0 },
    { 8, 0 },
}; /* 0x00412148 */
char s_libscfVersion[16] = "PsIIlibscf  2500"; /* 0x00412188 */
/* of a T10K: Japanese time (minutes from Greenwich), 4:3, YYYY/MM/DD, Japanese, ... */
struct ScfT10K s_scf = { 540, 0, 0, 0, 0, 0, 0 }; /* 0x00412198 */
char s_romName[16] = ""; /* 0x004121a0 */
