// cc: 2.9+2.96 -O2 -G0
/* image: 0x80075000 at 0x00410ba8, s_tlbCode, 816 bytes */
/* A program of the kernel: libkernl's InitTLBFunctions copies it to 0x80075000 and gives its routines their system calls
   (85 to 89), and 3 to the memory for the arguments of a program. */
#include "../include/hw.h"

typedef unsigned int u_int;

struct SyscallEntry {
    int number;
    void *fn;
};

#define NTLB     48

extern struct SyscallEntry k_tlbCalls[]; /* 0x80075300 */
extern char k_arguments[]; /* 0x80075330 behind the program: SetArg writes the arguments there */

/* 0x80075000 (56 B) where the routine for a system call is */
void *GetEntryAddress(int number)
{
    int i;

    for (i = 0; (u_int)i < 6; i++)
        if (number == k_tlbCalls[i].number)
            return k_tlbCalls[i].fn;
    return 0;
}

/* 0x80075038 (144 B) an entry anywhere; its index. Only for the program's part of the addresses */
int PutTLBEntry(int mask, u_int hi, int lo0, int lo1)
{
    switch ((hi >> 24) & 0xf0) {
    case 0x00:
    case 0x20:
    case 0x30:
    case 0x40:
        goto mapped;                    /* only these are mapped by the TLB */
    case 0x10:
    case 0x50:
    case 0x60:
        break;
    }
    return -1;
mapped:
    set_cop0_page_mask(mask);
    set_cop0_entry_hi(hi);
    set_cop0_entry_lo0(lo0);
    set_cop0_entry_lo1(lo1);
    sync_pipeline();
    tlb_write_random();
    sync_pipeline();
    tlb_probe();
    sync_pipeline();
    return cop0_index();
}

/* 0x800750c8 (64 B) */
int SetTLBEntry(u_int i, int mask, int hi, int lo0, int lo1)
{
    if (i >= NTLB)
        return -1;
    set_cop0_index(i);
    set_cop0_page_mask(mask);
    set_cop0_entry_hi(hi);
    set_cop0_entry_lo0(lo0);
    set_cop0_entry_lo1(lo1);
    sync_pipeline();
    tlb_write();
    sync_pipeline();
    return i;
}

/* 0x80075108 (80 B) */
int GetTLBEntry(u_int i, int *mask, int *hi, int *lo0, int *lo1)
{
    if (i >= NTLB)
        return -1;
    set_cop0_index(i);
    sync_pipeline();
    tlb_read();
    sync_pipeline();
    *mask = cop0_page_mask();
    *hi = cop0_entry_hi();
    *lo0 = cop0_entry_lo0();
    *lo1 = cop0_entry_lo1();
    return i;
}

/* 0x80075158 (80 B) the entry of an address: its index, or -1 */
int ProbeTLBEntry(int hi, int *mask, int *lo0, int *lo1)
{
    int i;

    set_cop0_entry_hi(hi);
    sync_pipeline();
    tlb_probe();
    sync_pipeline();
    i = cop0_index();
    if (i < 0) {
        i = -1;
    } else {
        tlb_read();
        sync_pipeline();
        *mask = cop0_page_mask();
        *lo0 = cop0_entry_lo0();
        *lo1 = cop0_entry_lo1();
    }
    return i;
}

#define SCRATCHPAD2 0x70004000                  /* behind the 16 KB of the scratchpad */

/* 0x800751a8 (304 B) show 8 KB of memory (above the first MB) at 0x70004000, as if the scratchpad went on; 0: no more */
int ExpandScratchPad(u_int page)
{
    int mask, lo0, lo1, i, hi, wired;

    if ((page & 0xfff) || page - 1 < 0xfffff)
        return -1;
    i = ProbeTLBEntry(SCRATCHPAD2, &mask, &lo0, &lo1);
    if (i < 0) {
        if (page == 0)
            return 0;
        get_cop0_wired(i);
        set_cop0_wired(i + 1);
        sync_pipeline();
    } else if (page == 0) {
        wired = i - 1;
        hi = 0xe0010000 + (wired << 13);
        get_cop0_wired(wired);
        wired--;
        set_cop0_wired(wired);
        set_cop0_index(i);
        clear_cop0_page_mask();
        set_cop0_entry_hi(hi);
        clear_cop0_entry_lo0();
        clear_cop0_entry_lo1();
        sync_pipeline();
        tlb_write();
        sync_pipeline();
        return 0;
    }
    mask = 0;
    hi = SCRATCHPAD2;
    lo0 = ((page & 0xfffff000) >> 6) | 0x1f;
    lo1 = (((page + 0x1000) & 0xfffff000) >> 6) | 0x1f;
    set_cop0_index(i);
    set_cop0_page_mask(mask);
    set_cop0_entry_hi(hi);
    set_cop0_entry_lo0(lo0);
    set_cop0_entry_lo1(lo1);
    sync_pipeline();
    tlb_write();
    sync_pipeline();
    return i;
}

struct SyscallEntry k_tlbCalls[6] = {
    { 85, PutTLBEntry },
    { 86, SetTLBEntry },
    { 87, GetTLBEntry },
    { 88, ProbeTLBEntry },
    { 89, ExpandScratchPad },
    { 3, k_arguments },
}; /* 0x80075300 */
