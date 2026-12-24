/* adler32.cpp - curated reconstruction of zlib's adler32.c (0x3458f0-
 * 0x345a8f; the TU name is zlib's, there are no asserts): the Adler-32
 * checksum. The first of zlib's modules (linked in alphabetical order);
 * LineBreaker.cpp (PerlinNoise) ends before it; deflate.cpp follows.
 *
 * Checked against the disassembly.
 */
/* Matching note (2026-11-15): this zlib module came prebuilt from another
 * toolchain than the game's MWCC - its register moves are `paddub rd, rs,
 * zero` and it saves ra with `sq`. MWCC 3.0, 3.0.1 and 3.0.3 and ee-gcc
 * 2.9-991111, 2.95.x and 3.2 were tried and none reproduces it. So under
 * MWCC (unless ZLIB_C is defined) each function is its original instructions
 * transcribed as an `asm` function by tools/zasm.py; the reconstructed C is
 * kept under #else, for other compilers and the port, and still compiles.
 * In the asm, calls are symbolic but data addresses are the original's
 * absolute lui/addiu immediates and gp offsets, so these functions are not
 * relocatable as they stand: a relinked build must keep zlib's data where it
 * was, or use the C. Lines MWCC would assemble differently (div/divu are
 * macros, `or rd, rs, zero` becomes daddu, a nop outside a delay slot is
 * dropped) are `.word`s with the instruction in a comment, and each function
 * sits in `#pragma peephole off` / `global_optimizer off` because MWCC also
 * rewrites asm blocks (it folded a load through a register the call had
 * clobbered).
 */
#include "curated/zlib_internal.h"

#define BASE                    65521L  /* largest prime smaller than 65536 */
#define NMAX                    5552    /* largest n with 255n(n+1)/2 + (n+1)(BASE-1) < 2^32 */

#define DO1(buf, i)             { s1 += buf[i]; s2 += s1; }
#define DO2(buf, i)             DO1(buf, i); DO1(buf, i + 1);
#define DO4(buf, i)             DO2(buf, i); DO2(buf, i + 2);
#define DO8(buf, i)             DO4(buf, i); DO4(buf, i + 4);
#define DO16(buf)               DO8(buf, 0); DO8(buf, 8);

/* 0x003458f0 (412 B) the checksum carried on over buf (1 for a NULL buf);
   the modulo is the 64-bit runtime's (uLong is 64 bits) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm u64 adler32(u64 adler, const u8 *buf, u32 len)
{
    .set noreorder
    addiu sp, sp, -80
    sq ra, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    dsrl v0, a0, 0x10
    paddub s3, a1, zero
    paddub s2, a2, zero
    andi s0, a0, 0xffff
    bne s3, zero, L_345928
    andi s1, v0, 0xffff
    beq zero, zero, L_345a70
    addiu v0, zero, 1
L_345928:
    beq s2, zero, L_345a6c
    dsll v0, s1, 0x10
L_345930:
    sltiu at, s2, 5552
    addiu t0, zero, 5552
    movn t0, s2, at
    slti v0, t0, 16
    bne v0, zero, L_345a18
    subu s2, s2, t0
L_345948:
    lbu a3, 0(s3)
    addiu t0, t0, -16
    lbu a2, 1(s3)
    lbu a1, 2(s3)
    lbu a0, 3(s3)
    lbu v1, 4(s3)
    daddu s0, s0, a3
    daddu s1, s1, s0
    daddu s0, s0, a2
    daddu s1, s1, s0
    daddu s0, s0, a1
    daddu s1, s1, s0
    daddu s0, s0, a0
    daddu s1, s1, s0
    daddu s0, s0, v1
    lbu v0, 5(s3)
    daddu s1, s1, s0
    lbu a3, 6(s3)
    lbu a2, 7(s3)
    lbu a1, 8(s3)
    lbu a0, 9(s3)
    daddu s0, s0, v0
    daddu s1, s1, s0
    daddu s0, s0, a3
    daddu s1, s1, s0
    daddu s0, s0, a2
    daddu s1, s1, s0
    daddu s0, s0, a1
    daddu s1, s1, s0
    daddu s0, s0, a0
    lbu v1, 10(s3)
    daddu s1, s1, s0
    lbu v0, 11(s3)
    lbu a1, 12(s3)
    lbu a0, 13(s3)
    slti at, t0, 16
    daddu s0, s0, v1
    daddu s1, s1, s0
    daddu s0, s0, v0
    daddu s1, s1, s0
    daddu s0, s0, a1
    daddu s1, s1, s0
    daddu s0, s0, a0
    lbu v1, 14(s3)
    lbu v0, 15(s3)
    daddu s1, s1, s0
    daddu s0, s0, v1
    daddu s1, s1, s0
    daddu s0, s0, v0
    addiu s3, s3, 16
    beq at, zero, L_345948
    daddu s1, s1, s0
L_345a18:
    beq t0, zero, L_345a44
    paddub a0, s0, zero
L_345a20:
    lbu v0, 0(s3)
    addiu t0, t0, -1
    daddu s0, s0, v0
    addiu s3, s3, 1
    daddu s1, s1, s0
    bne t0, zero, L_345a20
    nop
    .word 0x00000000  /* nop */
    paddub a0, s0, zero
L_345a44:
    .word 0x0c0ecf92
    ori a1, zero, 0xfff1
    paddub a0, s1, zero
    paddub s0, v0, zero
    .word 0x0c0ecf92
    ori a1, zero, 0xfff1
    bne s2, zero, L_345930
    paddub s1, v0, zero
    .word 0x00000000  /* nop */
    dsll v0, s1, 0x10
L_345a6c:
    or v0, v0, s0
L_345a70:
    lq ra, 64(sp)
    lq s3, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 80
}
#pragma pop
#else
u64 adler32(u64 adler, const u8 *buf, u32 len)
{
    uLong s1 = adler & 0xffff;
    uLong s2 = (adler >> 16) & 0xffff;
    int k;

    if (buf == Z_NULL)
        return 1L;
    while (len > 0) {
        k = len < NMAX ? (int)len : NMAX;
        len -= k;
        while (k >= 16) {
            DO16(buf);
            buf += 16;
            k -= 16;
        }
        if (k != 0) {
            do {
                s1 += *buf++;
                s2 += s1;
            } while (--k);
        }
        s1 %= BASE;
        s2 %= BASE;
    }
    return (s2 << 16) | s1;
}
#endif
