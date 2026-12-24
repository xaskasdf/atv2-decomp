#!/usr/bin/env python3
"""vu1.py - the VU1 instruction set as text and back (Sony's mnemonics, our own operand syntax).

An instruction is a 64-bit pair: the upper (FMAC) word and the lower word, written on one line as
    <upper> | <lower>
    mulax.xyzw vf01, vf02 [E] | lq.xyzw vf03, 2(vi04)
With the upper word's I bit set the lower word is a float immediate: `| loi 0x3f800000`.
Branch targets are VU code addresses (instruction units): `ibne vi01, vi02, L_0123`.
decode(lower, upper, pc) -> text; encode(text, pc) -> (lower, upper). A word whose bits this table does not
reproduce exactly is written raw: `.upper 0x...` / `.lower 0x...`, so text <-> words is always lossless."""

XYZW = 'xyzw'


def dest_s(d):
    s = ''.join(XYZW[i] for i in range(4) if d & (8 >> i))
    return s or '_'


def dest_v(s):
    if s == '_':
        return 0
    return sum(8 >> XYZW.index(c) for c in s)


def sx(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


# ---------------------------------------------------------------------------------------------------- upper
UP_STD = {0x28: 'add', 0x29: 'madd', 0x2a: 'mul', 0x2b: 'max', 0x2c: 'sub', 0x2d: 'msub', 0x2e: 'opmsub',
          0x2f: 'mini'}
UP_BC = {0x00: 'add', 0x04: 'sub', 0x08: 'madd', 0x0c: 'msub', 0x10: 'max', 0x14: 'mini', 0x18: 'mul'}
UP_Q = {0x1c: 'mulq', 0x20: 'addq', 0x21: 'maddq', 0x24: 'subq', 0x25: 'msubq'}
UP_I = {0x1d: 'maxi', 0x1e: 'muli', 0x1f: 'minii', 0x22: 'addi', 0x23: 'maddi', 0x26: 'subi', 0x27: 'msubi'}
EX_ACC_BC = {0x00: 'adda', 0x04: 'suba', 0x08: 'madda', 0x0c: 'msuba', 0x18: 'mula'}
EX_FT_FS = {0x10: 'itof0', 0x11: 'itof4', 0x12: 'itof12', 0x13: 'itof15', 0x14: 'ftoi0', 0x15: 'ftoi4',
            0x16: 'ftoi12', 0x17: 'ftoi15', 0x1d: 'abs'}
EX_ACC_Q = {0x1c: 'mulaq', 0x20: 'addaq', 0x21: 'maddaq', 0x24: 'subaq', 0x25: 'msubaq'}
EX_ACC_I = {0x1e: 'mulai', 0x22: 'addai', 0x23: 'maddai', 0x26: 'subai', 0x27: 'msubai'}
EX_ACC = {0x28: 'adda', 0x29: 'madda', 0x2a: 'mula', 0x2c: 'suba', 0x2d: 'msuba', 0x2e: 'opmula'}
FLAGS = [(30, 'E'), (29, 'M'), (28, 'D'), (27, 'T')]


def _up_fields(w):
    return (w >> 21) & 15, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31, w & 63


def decode_upper(w):
    """-> (text without flags, flags string) or None"""
    d, ft, fs, fd, op = _up_fields(w)
    if op in UP_STD:
        return '%s.%s vf%02d, vf%02d, vf%02d' % (UP_STD[op], dest_s(d), fd, fs, ft)
    if op < 0x1c and (op & ~3) in UP_BC:
        return '%s%s.%s vf%02d, vf%02d, vf%02d' % (UP_BC[op & ~3], XYZW[op & 3], dest_s(d), fd, fs, ft)
    if op in UP_Q and ft == 0:
        return '%s.%s vf%02d, vf%02d' % (UP_Q[op], dest_s(d), fd, fs)
    if op in UP_I and ft == 0:
        return '%s.%s vf%02d, vf%02d' % (UP_I[op], dest_s(d), fd, fs)
    if op >= 0x3c:
        x = (fd << 2) | (op & 3)
        if x < 0x1c and (x & ~3) in EX_ACC_BC:
            return '%s%s.%s vf%02d, vf%02d' % (EX_ACC_BC[x & ~3], XYZW[x & 3], dest_s(d), fs, ft)
        if x in EX_FT_FS:
            return '%s.%s vf%02d, vf%02d' % (EX_FT_FS[x], dest_s(d), ft, fs)
        if x in EX_ACC_Q and ft == 0:
            return '%s.%s vf%02d' % (EX_ACC_Q[x], dest_s(d), fs)
        if x in EX_ACC_I and ft == 0:
            return '%s.%s vf%02d' % (EX_ACC_I[x], dest_s(d), fs)
        if x in EX_ACC:
            return '%s.%s vf%02d, vf%02d' % (EX_ACC[x], dest_s(d), fs, ft)
        if x == 0x1f:
            return 'clipw.%s vf%02d, vf%02d' % (dest_s(d), fs, ft)
        if x == 0x2f and d == 0 and ft == 0 and fs == 0:
            return 'nop'
    return None


def _regs(s):
    return [int(t.strip()[2:]) for t in s.split(',')] if s.strip() else []


def encode_upper(text):
    mn, _, ops = text.partition(' ')
    name, _, dst = mn.partition('.')
    r = _regs(ops)
    d = dest_v(dst) if dst else 0
    ext = lambda x, ft, fs: (d << 21) | (ft << 16) | (fs << 11) | ((x >> 2) << 6) | 0x3c | (x & 3)
    inv = lambda tab: {v: k for k, v in tab.items()}
    if name == 'nop':
        return ext(0x2f, 0, 0)
    if name == 'clipw':
        return ext(0x1f, r[1], r[0])
    for tab in (UP_STD,):
        if name in inv(tab):
            return (d << 21) | (r[2] << 16) | (r[1] << 11) | (r[0] << 6) | inv(tab)[name]
    if name in inv(UP_Q):
        return (d << 21) | (r[1] << 11) | (r[0] << 6) | inv(UP_Q)[name]
    if name in inv(UP_I):
        return (d << 21) | (r[1] << 11) | (r[0] << 6) | inv(UP_I)[name]
    if name in inv(EX_FT_FS):
        return ext(inv(EX_FT_FS)[name], r[0], r[1])
    if name in inv(EX_ACC_Q):
        return ext(inv(EX_ACC_Q)[name], 0, r[0])
    if name in inv(EX_ACC_I):
        return ext(inv(EX_ACC_I)[name], 0, r[0])
    if name in inv(EX_ACC):
        return ext(inv(EX_ACC)[name], r[1], r[0])
    base, bc = name[:-1], name[-1]
    if bc in XYZW and base in inv(EX_ACC_BC) and len(r) == 2:
        return ext(inv(EX_ACC_BC)[base] | XYZW.index(bc), r[1], r[0])
    if bc in XYZW and base in inv(UP_BC) and len(r) == 3:
        return (d << 21) | (r[2] << 16) | (r[1] << 11) | (r[0] << 6) | inv(UP_BC)[base] | XYZW.index(bc)
    raise ValueError('upper: ' + text)


# ---------------------------------------------------------------------------------------------------- lower
LO_IREG = {0x30: 'iadd', 0x31: 'isub', 0x34: 'iand', 0x35: 'ior'}
EX_E_P = {0x70: 'esadd', 0x71: 'ersadd', 0x72: 'eleng', 0x73: 'erleng', 0x74: 'eatanxy', 0x75: 'eatanxz',
          0x76: 'esum'}
EX_E_PF = {0x78: 'esqrt', 0x79: 'ersqrt', 0x7a: 'ercpr', 0x7c: 'esin', 0x7d: 'eatan', 0x7e: 'eexp'}
LO7 = {0x00: 'lq', 0x01: 'sq', 0x04: 'ilw', 0x05: 'isw', 0x08: 'iaddiu', 0x09: 'isubiu', 0x10: 'fceq',
       0x11: 'fcset', 0x12: 'fcand', 0x13: 'fcor', 0x14: 'fseq', 0x15: 'fsset', 0x16: 'fsand', 0x17: 'fsor',
       0x18: 'fmeq', 0x1a: 'fmand', 0x1b: 'fmor', 0x1c: 'fcget', 0x20: 'b', 0x21: 'bal', 0x24: 'jr',
       0x25: 'jalr', 0x28: 'ibeq', 0x29: 'ibne', 0x2c: 'ibltz', 0x2d: 'ibgtz', 0x2e: 'iblez', 0x2f: 'ibgez'}


def _lab(pc, imm):
    return 'L_%04x' % ((pc + 1 + imm) & 0xffff)


def decode_lower(w, pc):
    d, ft, fs, fd, op = (w >> 21) & 15, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31, w & 63
    if (w >> 25) == 0x40:
        if op in LO_IREG and d == 0:
            return '%s vi%02d, vi%02d, vi%02d' % (LO_IREG[op], fd, fs, ft)
        if op == 0x32 and d == 0:
            return 'iaddi vi%02d, vi%02d, %d' % (ft, fs, sx(fd, 5))
        if op < 0x3c:
            return None
        x = (fd << 2) | (op & 3)
        fsf, ftf = d & 3, d >> 2
        if x == 0x30:
            return 'nop' if d == 0 and ft == 0 and fs == 0 else 'move.%s vf%02d, vf%02d' % (dest_s(d), ft, fs)
        if x == 0x31:
            return 'mr32.%s vf%02d, vf%02d' % (dest_s(d), ft, fs)
        if x == 0x34:
            return 'lqi.%s vf%02d, (vi%02d++)' % (dest_s(d), ft, fs)
        if x == 0x35:
            return 'sqi.%s vf%02d, (vi%02d++)' % (dest_s(d), fs, ft)
        if x == 0x36:
            return 'lqd.%s vf%02d, (--vi%02d)' % (dest_s(d), ft, fs)
        if x == 0x37:
            return 'sqd.%s vf%02d, (--vi%02d)' % (dest_s(d), fs, ft)
        if x in (0x38, 0x3a):
            return '%s Q, vf%02d%s, vf%02d%s' % ('div' if x == 0x38 else 'rsqrt', fs, XYZW[fsf], ft, XYZW[ftf])
        if x == 0x39 and fs == 0 and fsf == 0:
            return 'sqrt Q, vf%02d%s' % (ft, XYZW[ftf])
        if x == 0x3b and w == 0x800003bf:
            return 'waitq'
        if x == 0x3c and ftf == 0:
            return 'mtir vi%02d, vf%02d%s' % (ft, fs, XYZW[fsf])
        if x == 0x3d:
            return 'mfir.%s vf%02d, vi%02d' % (dest_s(d), ft, fs)
        if x in (0x3e, 0x3f):
            return '%s.%s vi%02d, (vi%02d)' % ('ilwr' if x == 0x3e else 'iswr', dest_s(d), ft, fs)
        if x in (0x40, 0x41) and fs == 0:
            return '%s.%s vf%02d, R' % ('rnext' if x == 0x40 else 'rget', dest_s(d), ft)
        if x in (0x42, 0x43) and ft == 0 and ftf == 0:
            return '%s R, vf%02d%s' % ('rinit' if x == 0x42 else 'rxor', fs, XYZW[fsf])
        if x == 0x64 and fs == 0:
            return 'mfp.%s vf%02d, P' % (dest_s(d), ft)
        if x in (0x68, 0x69) and d == 0 and fs == 0:
            return '%s vi%02d' % ('xtop' if x == 0x68 else 'xitop', ft)
        if x == 0x6c and d == 0 and ft == 0:
            return 'xgkick vi%02d' % fs
        if x in EX_E_P and ft == 0:
            return '%s.%s P, vf%02d' % (EX_E_P[x], dest_s(d), fs)
        if x in EX_E_PF and ft == 0 and ftf == 0:
            return '%s P, vf%02d%s' % (EX_E_PF[x], fs, XYZW[fsf])
        if x == 0x7b and w == 0x800007bf:
            return 'waitp'
        return None
    if (w >> 31):
        return None
    o = w >> 25
    if o not in LO7:
        return None
    mn = LO7[o]
    i11 = sx(w & 0x7ff, 11)
    if mn in ('lq', 'ilw', 'isw'):
        return '%s.%s %s%02d, %d(vi%02d)' % (mn, dest_s(d), 'vf' if mn == 'lq' else 'vi', ft, i11, fs)
    if mn == 'sq':
        return 'sq.%s vf%02d, %d(vi%02d)' % (dest_s(d), fs, i11, ft)
    if mn in ('iaddiu', 'isubiu'):
        return '%s vi%02d, vi%02d, 0x%x' % (mn, ft, fs, (d << 11) | (w & 0x7ff))
    if mn in ('fceq', 'fcand', 'fcor', 'fcset') and not (w & 0x01000000):
        return '%s 0x%06x' % (mn, w & 0xffffff)
    if mn in ('fseq', 'fsand', 'fsor', 'fsset') and fs == 0 and not (w & 0x01c00000):
        return '%s vi%02d, 0x%03x' % (mn, ft, (((w >> 21) & 1) << 11) | (w & 0x7ff))
    if mn in ('fmeq', 'fmand', 'fmor') and d == 0 and (w & 0x7ff) == 0:
        return '%s vi%02d, vi%02d' % (mn, ft, fs)
    if mn == 'fcget' and d == 0 and fs == 0 and (w & 0x7ff) == 0:
        return 'fcget vi%02d' % ft
    if mn in ('b', 'bal') and d == 0 and fs == 0:
        return ('b %s' % _lab(pc, i11)) if mn == 'b' and ft == 0 else 'bal vi%02d, %s' % (ft, _lab(pc, i11))
    if mn in ('jr', 'jalr') and d == 0 and (w & 0x7ff) == 0:
        return ('jr vi%02d' % fs) if mn == 'jr' and ft == 0 else 'jalr vi%02d, vi%02d' % (ft, fs)
    if mn in ('ibeq', 'ibne') and d == 0:
        return '%s vi%02d, vi%02d, %s' % (mn, ft, fs, _lab(pc, i11))
    if mn in ('ibltz', 'ibgtz', 'iblez', 'ibgez') and d == 0 and ft == 0:
        return '%s vi%02d, %s' % (mn, fs, _lab(pc, i11))
    return None


def _target(tok, pc):
    t = int(tok.strip()[2:], 16)
    imm = t - (pc + 1)
    if not -1024 <= imm < 1024:
        imm &= 0xffff
        imm = sx(imm, 16)
    return imm & 0x7ff


def _vf_field(tok):
    tok = tok.strip()
    return int(tok[2:4]), XYZW.index(tok[4])


def encode_lower(text, pc):
    mn, _, ops = text.partition(' ')
    name, _, dst = mn.partition('.')
    d = dest_v(dst) if dst else 0
    args = [a.strip() for a in ops.split(',')] if ops.strip() else []
    sp = lambda ft, fs, fd, op: (0x40 << 25) | (d << 21) | (ft << 16) | (fs << 11) | (fd << 6) | op
    ex = lambda x, ft, fs, dd=None: (0x40 << 25) | ((d if dd is None else dd) << 21) | (ft << 16) | (fs << 11) \
        | ((x >> 2) << 6) | 0x3c | (x & 3)
    reg = lambda t: int(t.strip().strip('()+-')[2:4])
    if name == 'nop':
        return 0x8000033c
    if name == 'waitq':
        return 0x800003bf
    if name == 'waitp':
        return 0x800007bf
    inv = {v: k for k, v in LO_IREG.items()}
    if name in inv:
        return sp(reg(args[2]), reg(args[1]), reg(args[0]), inv[name])
    if name == 'iaddi':
        return sp(reg(args[0]), reg(args[1]), int(args[2]) & 31, 0x32)
    if name in ('move', 'mr32'):
        return ex(0x30 if name == 'move' else 0x31, reg(args[0]), reg(args[1]))
    if name in ('lqi', 'lqd'):
        return ex(0x34 if name == 'lqi' else 0x36, reg(args[0]), reg(args[1]))
    if name in ('sqi', 'sqd'):
        return ex(0x35 if name == 'sqi' else 0x37, reg(args[1]), reg(args[0]))
    if name in ('div', 'rsqrt'):
        fs, fsf = _vf_field(args[1])
        ft, ftf = _vf_field(args[2])
        return ex(0x38 if name == 'div' else 0x3a, ft, fs, (ftf << 2) | fsf)
    if name == 'sqrt':
        ft, ftf = _vf_field(args[1])
        return ex(0x39, ft, 0, ftf << 2)
    if name == 'mtir':
        fs, fsf = _vf_field(args[1])
        return ex(0x3c, reg(args[0]), fs, fsf)
    if name == 'mfir':
        return ex(0x3d, reg(args[0]), reg(args[1]))
    if name in ('ilwr', 'iswr'):
        return ex(0x3e if name == 'ilwr' else 0x3f, reg(args[0]), reg(args[1]))
    if name in ('rnext', 'rget'):
        return ex(0x40 if name == 'rnext' else 0x41, reg(args[0]), 0)
    if name in ('rinit', 'rxor'):
        fs, fsf = _vf_field(args[1])
        return ex(0x42 if name == 'rinit' else 0x43, 0, fs, fsf)
    if name == 'mfp':
        return ex(0x64, reg(args[0]), 0)
    if name in ('xtop', 'xitop'):
        return ex(0x68 if name == 'xtop' else 0x69, reg(args[0]), 0, 0)
    if name == 'xgkick':
        return ex(0x6c, 0, reg(args[0]), 0)
    inv = {v: k for k, v in EX_E_P.items()}
    if name in inv:
        return ex(inv[name], 0, reg(args[1]))
    inv = {v: k for k, v in EX_E_PF.items()}
    if name in inv:
        fs, fsf = _vf_field(args[1])
        return ex(inv[name], 0, fs, fsf)
    inv = {v: k for k, v in LO7.items()}
    o = inv[name] << 25
    if name in ('lq', 'ilw', 'isw', 'sq'):
        off, _, base = args[1].partition('(')
        r0, r1 = reg(args[0]), int(base.strip(')')[2:])
        if name == 'sq':
            return o | (d << 21) | (r1 << 16) | (r0 << 11) | (int(off) & 0x7ff)
        return o | (d << 21) | (r0 << 16) | (r1 << 11) | (int(off) & 0x7ff)
    if name in ('iaddiu', 'isubiu'):
        imm = int(args[2], 0)
        return o | ((imm >> 11) << 21) | (reg(args[0]) << 16) | (reg(args[1]) << 11) | (imm & 0x7ff)
    if name in ('fceq', 'fcand', 'fcor', 'fcset'):
        return o | int(args[0], 0)
    if name in ('fseq', 'fsand', 'fsor', 'fsset'):
        imm = int(args[1], 0)
        return o | ((imm >> 11) << 21) | (reg(args[0]) << 16) | (imm & 0x7ff)
    if name in ('fmeq', 'fmand', 'fmor'):
        return o | (reg(args[0]) << 16) | (reg(args[1]) << 11)
    if name == 'fcget':
        return o | (reg(args[0]) << 16)
    if name == 'b':
        return o | _target(args[0], pc)
    if name == 'bal':
        return o | (reg(args[0]) << 16) | _target(args[1], pc)
    if name == 'jr':
        return o | (reg(args[0]) << 11)
    if name == 'jalr':
        return o | (reg(args[0]) << 16) | (reg(args[1]) << 11)
    if name in ('ibeq', 'ibne'):
        return o | (reg(args[0]) << 16) | (reg(args[1]) << 11) | _target(args[2], pc)
    if name in ('ibltz', 'ibgtz', 'iblez', 'ibgez'):
        return o | (reg(args[0]) << 11) | _target(args[1], pc)
    raise ValueError('lower: ' + text)


# ---------------------------------------------------------------------------------------------------- pairs
def decode(lower, upper, pc):
    flags = ''.join(' [%s]' % f for b, f in FLAGS if upper & (1 << b))
    u = decode_upper(upper & 0x07ffffff)
    if u is None or (u is not None and encode_upper(u) != (upper & 0x07ffffff)):
        u = '.upper 0x%08x' % (upper & 0x07ffffff)
    if upper & 0x80000000:
        lo = 'loi 0x%08x' % lower
    else:
        lo = decode_lower(lower, pc)
        try:
            if lo is None or encode_lower(lo, pc) != lower:
                lo = None
        except (ValueError, KeyError, IndexError):
            lo = None
        if lo is None:
            lo = '.lower 0x%08x' % lower
    return '%s%s | %s' % (u, flags, lo)


def encode(text, pc):
    up, _, lo = text.partition('|')
    up = up.strip()
    lo = lo.strip()
    flags = 0
    while up.endswith(']'):
        i = up.rindex('[')
        f = up[i + 1:-1]
        flags |= 1 << dict((n, b) for b, n in FLAGS)[f]
        up = up[:i].strip()
    u = int(up.split()[1], 16) if up.startswith('.upper') else encode_upper(up)
    if lo.startswith('loi'):
        return int(lo.split()[1], 16), u | flags | 0x80000000
    l_ = int(lo.split()[1], 16) if lo.startswith('.lower') else encode_lower(lo, pc)
    return l_, u | flags
