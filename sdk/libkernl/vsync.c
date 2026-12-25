// cc: 2.9+2.96 -O2 -G0
/* waiting for the vertical blank by polling the interrupt controller */
#include "../include/kernel.h"
#include "../include/hw.h"

#define INTC_STAT (*(volatile int *)0x1000f000)
#define INTC_VBLANK_S 4

/* 0x0035a630 (144 B) wait for the start of the next blank */
void VSync(void)
{
    int on;

    on = DIntr();
    INTC_STAT = INTC_VBLANK_S;
    sync_memory();
    if (on)
        EIntr();
    while (!(INTC_STAT & INTC_VBLANK_S))
        ;
    on = DIntr();
    INTC_STAT = INTC_VBLANK_S;
    sync_memory();
    if (on)
        EIntr();
}

/* 0x0035a6c0 (168 B) the same, and the CSR of the graphics synthesizer at that moment (its FIELD bit) */
long VSync2(void)
{
    volatile int flag;
    volatile long csr;
    int on;

    flag = 0;
    SetVSyncFlag(&flag, &csr);
    on = DIntr();
    INTC_STAT = INTC_VBLANK_S;
    sync_memory();
    if (on)
        EIntr();
    while (!(INTC_STAT & INTC_VBLANK_S) && flag == 0)
        ;
    on = DIntr();
    INTC_STAT = INTC_VBLANK_S;
    sync_memory();
    if (on)
        EIntr();
    return csr;
}
