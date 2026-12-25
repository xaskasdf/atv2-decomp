// cc: 2.9+2.96 -O2 -G0
/* Data cache: write back or drop the lines of an address range. */
#include "../include/kernel.h"
#include "../include/hw.h"

#define LINE_MASK 0xffffffc0

/* The data cache: 64 sets of two ways, 64 bytes a line. An operation by index takes the line's place in the cache: the
   address modulo 4096, and the way. */

/* one way of the set at index i: when the line's address is inside [lo, hi] do `operation` on it */
#define WAY(operation, i, way, lo, hi)              \
    {                                               \
        unsigned int address;                       \
        sync_memory();                              \
        cache_load_tag(i, way);                     \
        sync_memory();                              \
        address = cop0_tag_lo();                    \
        address = (address & 0xfffff000) + i;       \
        if (address >= lo && address <= hi) {       \
            sync_memory();                          \
            operation(i, way);                      \
            sync_memory();                          \
        }                                           \
    }

/* 0x0035a9f0 (168 B) write back and invalidate the lines from lo to hi */
void _sceSDC(unsigned int lo, unsigned int hi)
{
    int i;

    for (i = 0; i < 4096; i += 64) {
        WAY(cache_write_back_invalidate, i, 0, lo, hi)
        WAY(cache_write_back_invalidate, i, 1, lo, hi)
        sync_memory();
    }
}

/* 0x0035aa98 (128 B) write back and invalidate a range */
void SyncDCache(unsigned int lo, unsigned int hi)
{
    unsigned int on;

    on = cop0_status();
    on &= SR_EIE;
    if (on)
        DIntr();
    _sceSDC(lo & LINE_MASK, hi & LINE_MASK);
    if (on)
        EIntr();
}

/* 0x0035ab18 (24 B) the same from an interrupt handler */
void iSyncDCache(unsigned int lo, unsigned int hi)
{
    _sceSDC(lo & LINE_MASK, hi & LINE_MASK);
}

/* 0x0035ab30 (168 B) invalidate the lines from lo to hi */
void _sceIDC(unsigned int lo, unsigned int hi)
{
    int i;

    for (i = 0; i < 4096; i += 64) {
        WAY(cache_invalidate, i, 0, lo, hi)
        WAY(cache_invalidate, i, 1, lo, hi)
        sync_memory();
    }
}

/* 0x0035abd8 (128 B) invalidate a range */
void InvalidDCache(unsigned int lo, unsigned int hi)
{
    unsigned int on;

    on = cop0_status();
    on &= SR_EIE;
    if (on)
        DIntr();
    _sceIDC(lo & LINE_MASK, hi & LINE_MASK);
    if (on)
        EIntr();
}

/* 0x0035ac58 (24 B) the same from an interrupt handler */
void iInvalidDCache(unsigned int lo, unsigned int hi)
{
    _sceIDC(lo & LINE_MASK, hi & LINE_MASK);
}

/* 0x0035ac70 (16 B) is the program outside kernel mode with interrupts off? */
int _sceIntrOff(void)
{
    unsigned int sr;

    sr = cop0_status();
    return (sr ^ 1) & 1;
}
