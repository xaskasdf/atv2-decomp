// cc: 2.9+2.96 -O2 -G0
/* Enabling and disabling one interrupt cause: the system call with interrupts off, and a sync after it. */
#include "../include/kernel.h"
#include "../include/hw.h"

/* 0x0035ac80 (104 B) */
int DisableIntc(int cause)
{
    unsigned int on;
    int r;

    on = cop0_status();
    on &= SR_EIE;
    if (on)
        DIntr();
    r = _DisableIntc(cause);
    sync_memory();
    if (on)
        EIntr();
    return r;
}

/* 0x0035ace8 (104 B) */
int EnableIntc(int cause)
{
    unsigned int on;
    int r;

    on = cop0_status();
    on &= SR_EIE;
    if (on)
        DIntr();
    r = _EnableIntc(cause);
    sync_memory();
    if (on)
        EIntr();
    return r;
}

/* 0x0035ad50 (104 B) */
int DisableDmac(int cause)
{
    unsigned int on;
    int r;

    on = cop0_status();
    on &= SR_EIE;
    if (on)
        DIntr();
    r = _DisableDmac(cause);
    sync_memory();
    if (on)
        EIntr();
    return r;
}

/* 0x0035adb8 (104 B) */
int EnableDmac(int cause)
{
    unsigned int on;
    int r;

    on = cop0_status();
    on &= SR_EIE;
    if (on)
        DIntr();
    r = _EnableDmac(cause);
    sync_memory();
    if (on)
        EIntr();
    return r;
}

/* 0x0035ae20 (32 B) from an interrupt handler */
int iEnableIntc(int cause)
{
    int r = _iEnableIntc(cause);
    sync_memory();
    return r;
}

/* 0x0035ae40 (32 B) from an interrupt handler */
int iDisableIntc(int cause)
{
    int r = _iDisableIntc(cause);
    sync_memory();
    return r;
}

/* 0x0035ae60 (32 B) from an interrupt handler */
int iEnableDmac(int cause)
{
    int r = _iEnableDmac(cause);
    sync_memory();
    return r;
}

/* 0x0035ae80 (32 B) from an interrupt handler */
int iDisableDmac(int cause)
{
    int r = _iDisableDmac(cause);
    sync_memory();
    return r;
}
