/* mmi_ops.h - quadwords (lq, sq) and the EE's 128-bit integer operations
 * (MMI: eight halfwords or sixteen bytes at once) which the original has as
 * inline asm, under names; any other compiler gets the same in C. The
 * addresses are 16-byte aligned.
 */
#ifndef CURATED_MMI_OPS_H
#define CURATED_MMI_OPS_H

#ifdef __MWERKS__
/* *d = *s, a quadword through $t0 */
#define QWORD_COPY(d, s) \
    __asm__ __volatile__("lq $8, 0(%0)\n" "sq $8, 0(%1)\n" : : "r"(s), "r"(d) : "$8", "memory")
/* d[0] = *s0, d[1] = *s1: both read, then both stored */
#define QWORD_COPY2(d, s0, s1) \
    asm { \
        lq $t0, 0(s0); \
        lq $t1, 0(s1); \
        sq $t0, 0(d); \
        sq $t1, 16(d) \
    }
/* *p = 0 */
#define QWORD_ZERO(p)           asm { sq $zero, 0(p) }
/* a 4x4 matrix copied through $t0-$t3 (psx_render.h's Mat44_CopyQ goes through $at, $v0, $v1, $a0) */
#define Mat44_CopyT(dst, src) \
    __asm__ __volatile__( \
    "lq $8, 0(%1)\n" \
    "lq $9, 16(%1)\n" \
    "lq $10, 32(%1)\n" \
    "lq $11, 48(%1)\n" \
    "sq $8, 0(%0)\n" \
    "sq $9, 16(%0)\n" \
    "sq $10, 32(%0)\n" \
    "sq $11, 48(%0)\n" \
        : : "r"(dst), "r"(src) : "memory")
/* four pixels: p = (p & mask) + add - sub, each byte saturated */
#define MMI_BLEND_PIXELS4(p, mask, add, sub) \
    asm { \
        lq $t0, 0(p); \
        lq $t1, 0(mask); \
        pand $t0, $t0, $t1; \
        lq $t2, 0(add); \
        lq $t1, 0(sub); \
        paddub $t0, $t0, $t2; \
        psubub $t0, $t0, $t1; \
        sq $t0, 0(p) \
    }
/* eight points of the water stepped: from p (its heights h, those to the
   left and right, its velocities) and the rows after and before it (pn, ps)
   into c; the heights + 127 to hp. The acceleration is 75 x the four
   neighbours - 301 x the height - velocity / 64, a quarter of it added to
   the velocity (halfwords, saturated; clamped to +-16000 and the height to
   +-127; under 5 and 80 the point is at rest). cm1 (the cell before c) gets
   the heights to its right and c those to its left, from the last cell's
   heights at pp; pp = c's. The constants are quadwords of eight equal halfwords.
   (The .word is pmfhl.sh $t1: MWCC takes the second one in a row for a copy of the first and writes a move) */
#define MMI_WAVE_STEP8(c, cm1, hp, pp, p, pn, ps, k75, km301, km1, km16000, k16000, km127, k127, km5, k5, km80, k80) \
    asm { \
        lq $t0, 16(p); \
        lq $t1, 32(p); \
        lq $t2, 0(pn); \
        lq $t3, 0(ps); \
        paddsh $t4, $t0, $t1; \
        paddsh $t5, $t2, $t3; \
        paddsh $t0, $t4, $t5; \
        lq $t1, 0(k75); \
        pmulth $t2, $t0, $t1; \
        lq $t4, 0(p); \
        lq $t5, 0(km301); \
        pmaddh $t2, $t4, $t5; \
        lq $t6, 48(p); \
        psrah $t5, $t6, 6; \
        lq $t1, 0(km1); \
        pmaddh $t2, $t5, $t1; \
        pmflo $t0; \
        pmfhi $t1; \
        pmfhl.sh $t0; \
        psrah $t0, $t0, 2; \
        paddsh $t6, $t0, $t6; \
        lq $t2, 0(km16000); \
        lq $t3, 0(k16000); \
        pmaxh $t6, $t6, $t2; \
        pminh $t6, $t6, $t3; \
        psrah $t0, $t6, 8; \
        paddsh $t4, $t4, $t0; \
        lq $t0, 0(km127); \
        lq $t1, 0(k127); \
        pmaxh $t4, $t4, $t0; \
        pminh $t4, $t4, $t1; \
        lq $t0, 0(km5); \
        lq $t1, 0(k5); \
        pcgth $t0, $t4, $t0; \
        pcgth $t1, $t1, $t4; \
        pmulth $t0, $t0, $t1; \
        pmfhl.sh $t0; \
        lq $t2, 0(km80); \
        lq $t3, 0(k80); \
        pcgth $t2, $t6, $t2; \
        pcgth $t3, $t3, $t6; \
        pmulth $t2, $t2, $t3; \
        pmfhl.sh $t2; \
        pmulth $t0, $t0, $t2; \
        pmfhl.sh $t0; \
        pmulth $t1, $t0, $t4; \
        nop; \
        nop; \
        .word 0x70004930; \
        psubh $t4, $t4, $t1; \
        pmulth $t1, $t0, $t6; \
        nop; \
        nop; \
        .word 0x70004930; \
        psubh $t6, $t6, $t1; \
        sq $t4, 0(c); \
        sq $t6, 48(c); \
        lq $t1, 0(k127); \
        paddsh $t1, $t4, $t1; \
        sq $t1, 0(hp); \
        lq $t3, 0(pp); \
        mtsah $zero, 1; \
        qfsrv $t2, $t4, $t3; \
        sq $t2, 32(cm1); \
        mtsah $zero, 15; \
        qfsrv $t2, $t4, $t3; \
        sq $t2, 16(c); \
        sq $t4, 0(pp) \
    }
/* the row's last cell: the heights to its right, 0 past the end */
#define MMI_WAVE_ROW_END(cm1, pp) \
    asm { \
        mtsah $zero, 1; \
        lq $t3, 0(pp); \
        qfsrv $t2, $zero, $t3; \
        sq $t2, 32(cm1) \
    }
/* 0x700 quadwords of heights (halfwords; rows of 0x80) to pixels: the height, the slope along x (two
   points left minus one right) and along z (the row above minus the row
   below), each a byte with the bias at pb (0x80 in each even byte) added */
#define MMI_HEIGHTS_TO_NORMALS(out, f, pb) \
    asm { \
        addu $t8, $zero, f; \
        addu $t9, $zero, out; \
        lq $s1, 0(pb); \
        addiu $s0, $zero, 1792; \
        lq $t0, 0($t8); \
        lq $t1, -256($t8); \
        lq $t2, 256($t8); \
        lq $t3, -16($t8); \
        lq $t4, 16($t8); \
        nop; \
        L_nrm: \
        lq $zero, 384($t8); \
        lq $zero, 128($t8); \
        mtsah $zero, 6; \
        qfsrv $t5, $t0, $t3; \
        mtsah $zero, 1; \
        qfsrv $t6, $t4, $t0; \
        paddb $t5, $t5, $s1; \
        paddb $t6, $t6, $s1; \
        psubsb $t5, $t5, $t6; \
        paddb $t5, $t5, $s1; \
        pextlh $t6, $zero, $t5; \
        pextuh $t5, $zero, $t5; \
        mtsab $zero, 15; \
        qfsrv $t6, $t6, $zero; \
        qfsrv $t5, $t5, $zero; \
        paddb $t1, $t1, $s1; \
        paddb $t2, $t2, $s1; \
        psubsb $t1, $t1, $t2; \
        paddb $t1, $t1, $s1; \
        pextlh $t2, $zero, $t1; \
        pextuh $t1, $zero, $t1; \
        mtsab $zero, 14; \
        qfsrv $t2, $t2, $zero; \
        qfsrv $t1, $t1, $zero; \
        pextlh $t4, $zero, $t0; \
        pextuh $t3, $zero, $t0; \
        paddb $t1, $t1, $t5; \
        paddb $t2, $t2, $t6; \
        paddb $t1, $t1, $t3; \
        paddb $t2, $t2, $t4; \
        sq $t2, 0($t9); \
        sq $t1, 16($t9); \
        addiu $t8, $t8, 16; \
        addiu $t9, $t9, 32; \
        paddb $t3, $zero, $t0; \
        lq $t0, 0($t8); \
        lq $t1, -256($t8); \
        lq $t2, 256($t8); \
        lq $t4, 16($t8); \
        addi $s0, $s0, -1; \
        bnez $s0, L_nrm; \
        nop \
    }
#else
#define QWORD_COPY(d, s)                __builtin_memcpy((d), (s), 16)
#define QWORD_COPY2(d, s0, s1)          (__builtin_memcpy((d), (s0), 16), __builtin_memcpy((d) + 1, (s1), 16))
#define QWORD_ZERO(p)                   __builtin_memset((p), 0, 16)
#define QWORD_LOAD(q, src)              __builtin_memcpy(&(q), (src), 16)
#define QWORD_STORE_AT(p, off, q)       __builtin_memcpy((u8 *)(p) + (off), &(q), 16)
#define Mat44_CopyT(dst, src)           __builtin_memmove((dst), (src), 64)

static inline s32 Mmi_Clamp(s32 x, s32 lo, s32 hi)
{
    return x < lo ? lo : x > hi ? hi : x;
}
#define MMI_SAT16(x)    Mmi_Clamp((x), -0x8000, 0x7fff)

static inline void MMI_BLEND_PIXELS4(void *p, const void *mask, const void *add, const void *sub)
{
    u8 *b = (u8 *)p;
    s32 i;

    for (i = 0; i < 16; i++)
        b[i] = (u8)Mmi_Clamp(Mmi_Clamp((b[i] & ((const u8 *)mask)[i]) + ((const u8 *)add)[i], 0, 255) -
                             ((const u8 *)sub)[i], 0, 255);
}
/* (a cell: the heights, those to the left, those to the right, the velocities: eight halfwords each) */
static inline void MMI_WAVE_STEP8(void *c, void *cm1, void *hp, void *pp, const void *p, const void *pn,
                                  const void *ps, const s16 *k75, const s16 *km301, const s16 *km1,
                                  const s16 *km16000, const s16 *k16000, const s16 *km127, const s16 *k127,
                                  const s16 *km5, const s16 *k5, const s16 *km80, const s16 *k80)
{
    const s16 *in = (const s16 *)p, *north = (const s16 *)pn, *south = (const s16 *)ps;
    s16 *out = (s16 *)c, *left = (s16 *)cm1, *prev = (s16 *)pp, *shown = (s16 *)hp;
    s16 h[8], v[8];
    s32 i, sum, acc;

    for (i = 0; i < 8; i++) {
        sum = MMI_SAT16(MMI_SAT16(in[8 + i] + in[16 + i]) + MMI_SAT16(north[i] + south[i]));
        acc = sum * k75[i] + in[i] * km301[i] + (in[24 + i] >> 6) * km1[i];
        v[i] = (s16)Mmi_Clamp(MMI_SAT16((MMI_SAT16(acc) >> 2) + in[24 + i]), km16000[i], k16000[i]);
        h[i] = (s16)Mmi_Clamp(MMI_SAT16(in[i] + (v[i] >> 8)), km127[i], k127[i]);
        if (h[i] > km5[i] && h[i] < k5[i] && v[i] > km80[i] && v[i] < k80[i])
            h[i] = v[i] = 0;                                /* at rest */
    }
    for (i = 0; i < 8; i++) {
        out[i] = h[i];
        out[24 + i] = v[i];
        shown[i] = (s16)MMI_SAT16(h[i] + k127[i]);
        left[16 + i] = i < 7 ? prev[i + 1] : h[0];
        out[8 + i] = i > 0 ? h[i - 1] : prev[7];
    }
    for (i = 0; i < 8; i++)
        prev[i] = h[i];
}
static inline void MMI_WAVE_ROW_END(void *cm1, const void *pp)
{
    s32 i;

    for (i = 0; i < 8; i++)
        ((s16 *)cm1)[16 + i] = i < 7 ? ((const s16 *)pp)[i + 1] : 0;
}
/* the slope between the low bytes of two heights */
static inline u32 Mmi_Slope(s32 a, s32 b, u8 bias)
{
    return (u8)(Mmi_Clamp((s8)(u8)(a + bias) - (s8)(u8)(b + bias), -128, 127) + bias);
}
static inline void MMI_HEIGHTS_TO_NORMALS(u32 *out, const s16 *f, const void *pb)
{
    u8  bias = *(const u8 *)pb;
    s32 i;

    for (i = 0; i < 0x700 * 8; i++)
        out[i] = (u16)f[i] + (Mmi_Slope(f[i - 2], f[i + 1], bias) << 8) +
                 (Mmi_Slope(f[i - 0x80], f[i + 0x80], bias) << 16);
}
#endif

#endif /* CURATED_MMI_OPS_H */
