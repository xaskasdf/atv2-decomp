#!/usr/bin/env python3
"""vu1asm.py - the VU1 microprograms (0x003b5680-0x004044a0) as source: src/vu/<Name>.vsm.

    python3 tools/vu1asm.py dis      write src/vu/*.vsm from the image (overwrites)
    python3 tools/vu1asm.py check    assemble every src/vu/*.vsm and compare it with the image at its address

A program is what the game hands the VIF through DMA (MicroProgramStringTable names them):

    .program TerrainRendererClipCode 0x003b5d40    the DMA chain's address (its symbol; .alias adds names)
    .dmaref                                         a REF tag: the packet below, its size in quadwords
    .dmaend                                         an END tag
    .packet                                         the VIF stream: vifnop, mpg ADDR (the VU code address the
        mpg 0x0010                                  instructions after it load at; their count is implied)
    L_0010:                                         (a branch target)
        mulax.xyzw vf01, vf02 | lq.xyzw vf03, 2(vi04)
    .endpacket
    .pad 32                                         zero bytes up to the next program

(KickGSCode is a CNT chain: `.dmacnt` with its VIF stream inline, then `.dmaend`.) Instructions are tools/vu1.py's
`upper | lower` pairs."""
import os
import re
import struct
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import build
import vu1

LO, HI = 0x3b5680, 0x4044a0
VU_DIR = 'src/vu'


def image():
    e = build.load_elf()
    return bytes(build.extract_elf_bytes(e, LO, HI - LO))


def names():
    """address -> [symbol names] from the curated declarations; MicroProgramStringTable's strings for the rest"""
    out = {}
    for dd in ('include/curated', 'src/curated'):
        for fn in sorted(os.listdir(dd)):
            if fn.endswith(('.h', '.cpp')):
                for m in re.finditer(r'\b(\w+)\s*\[\s*\]\s*;[ \t]*/\*\s*(?:DAT_)?0x([0-9a-fA-F]{8})',
                                     open(os.path.join(dd, fn), errors='replace').read()):
                    a = int(m.group(2), 16)
                    if LO <= a < HI and m.group(1) not in out.setdefault(a, []):
                        out[a].append(m.group(1))
    return out


def vif_stream(d, a, end, lines):
    """the VIF codes and MPG blocks of [a, end) as source lines"""
    w = lambda x: struct.unpack_from('<I', d, x - LO)[0]
    targets = set()
    body = []
    while a < end:
        v = w(a)
        cmd, num, imm = (v >> 24) & 0xff, (v >> 16) & 0xff, v & 0xffff
        if cmd == 0x4a:
            n = num or 256
            body.append(('mpg', imm, n))
            p = a + 4
            for i in range(n):
                t = vu1.decode(w(p), w(p + 4), imm + i)
                body.append(('ins', imm + i, t))
                for m in re.finditer(r'L_([0-9a-f]{4})', t.split('|')[1]):
                    targets.add(int(m.group(1), 16))
                p += 8
            a = p
        elif v == 0:
            body.append(('vifnop',))
            a += 4
        else:
            body.append(('vif', v))
            a += 4
    for b in body:
        if b[0] == 'mpg':
            lines.append('    mpg 0x%04x' % b[1])
        elif b[0] == 'vifnop':
            lines.append('    vifnop')
        elif b[0] == 'vif':
            lines.append('    .vif 0x%08x' % b[1])
        else:
            if b[1] in targets:
                lines.append('L_%04x:' % b[1])
            lines.append('        ' + b[2])


def dis():
    d = image()
    w = lambda x: struct.unpack_from('<I', d, x - LO)[0]
    nm = names()
    os.makedirs(VU_DIR, exist_ok=True)
    progs = []
    a = LO
    while a < HI:
        t = w(a)
        if (t & 0xffff0000) == 0x30000000 and w(a + 4) == a + 0x20 and w(a + 0x10) == 0x70000000:
            progs.append((a, 'ref', t & 0xffff))
            a += 0x20 + (t & 0xffff) * 16
        elif (t & 0xffff0000) == 0x10000000 and (t & 0xffff):
            progs.append((a, 'cnt', t & 0xffff))
            a += 0x10 + (t & 0xffff) * 16 + 0x10
        else:
            a += 16
    written = []
    for k, (a, kind, qwc) in enumerate(progs):
        size = (0x20 if kind == 'ref' else 0x20) + qwc * 16
        nxt = progs[k + 1][0] if k + 1 < len(progs) else HI
        pad = nxt - (a + size)
        assert d[a + size - LO:nxt - LO] == bytes(pad), hex(a)
        n = nm.get(a, [])
        name = n[0] if n else 'VuProgram_%06x' % a
        lines = ['; %s - VU1 microprogram at 0x%08x (tools/vu1asm.py: the DMA chain that loads it into VU1 code '
                 'memory)' % (name, a)]
        if not n:
            lines.append('; nothing in the image points at it (not in MicroProgramStringTable): its name is ours')
        lines.append('.program %s 0x%08x' % (name, a))
        for al in n[1:]:
            lines.append('.alias %s' % al)
        if kind == 'ref':
            if w(a + 8) or w(a + 12):
                lines.append('.dmaref 0x%08x, 0x%08x' % (w(a + 8), w(a + 12)))
            else:
                lines.append('.dmaref')
            assert (w(a + 0x14), w(a + 0x18), w(a + 0x1c)) == (0, 0, 0)
            lines.append('.dmaend')
            lines.append('.packet')
            vif_stream(d, a + 0x20, a + 0x20 + qwc * 16, lines)
            lines.append('.endpacket')
        else:
            lines.append('.dmacnt')
            vif_stream(d, a + 8, a + 0x10 + qwc * 16, lines)
            e_ = a + 0x10 + qwc * 16
            assert (w(e_), w(e_ + 4), w(e_ + 8), w(e_ + 12)) == (0x70000000, 0, 0, 0)
            lines.append('.dmaend')
        if pad:
            lines.append('.pad %d' % pad)
        fn = os.path.join(VU_DIR, name + '.vsm')
        open(fn, 'w').write('\n'.join(lines) + '\n')
        written.append(fn)
    print('wrote %d programs' % len(written))


def assemble(path):
    """-> (address, bytes, [names])"""
    out = bytearray()
    addr = None
    syms = []
    mode = None
    tag_at = None
    stream = []        # ('word', v) | ('mpg', addr) | ('ins', text)
    pad = 0
    for raw in open(path):
        ln = raw.split(';')[0].rstrip()
        s = ln.strip()
        if not s or re.match(r'^L_[0-9a-f]{4}:$', s):
            continue
        if s.startswith('.program'):
            _, n, a = s.split()
            addr = int(a, 16)
            syms.append(n)
        elif s.startswith('.alias'):
            syms.append(s.split()[1])
        elif s.startswith('.dmaref'):
            mode = 'ref'
            vifw = [int(x, 16) for x in s[len('.dmaref'):].split(',')] if s != '.dmaref' else [0, 0]
        elif s == '.dmacnt':
            mode = 'cnt'
            stream = []
        elif s == '.packet':
            stream = []
        elif s in ('.endpacket', '.dmaend') and stream is not None and mode:
            if s == '.dmaend' and mode == 'ref' and not out:
                continue
            body = _stream_bytes(stream)
            if mode == 'ref':
                assert len(body) % 16 == 0, path
                out += struct.pack('<4I', 0x30000000 | (len(body) // 16), addr + 0x20, vifw[0], vifw[1])
                out += struct.pack('<4I', 0x70000000, 0, 0, 0)
                out += body
            else:
                assert (len(body) - 8) % 16 == 0, path
                out += struct.pack('<2I', 0x10000000 | ((len(body) - 8) // 16), 0)
                out += body
                out += struct.pack('<4I', 0x70000000, 0, 0, 0)
            stream = None
        elif s.startswith('.pad'):
            pad = int(s.split()[1])
        elif s == 'vifnop':
            stream.append(('word', 0))
        elif s.startswith('.vif'):
            stream.append(('word', int(s.split()[1], 16)))
        elif s.startswith('mpg'):
            stream.append(('mpg', int(s.split()[1], 16)))
        else:
            stream.append(('ins', s))
    out += bytes(pad)
    return addr, bytes(out), syms


def _stream_bytes(stream):
    out = bytearray()
    i = 0
    while i < len(stream):
        k = stream[i]
        if k[0] == 'word':
            out += struct.pack('<I', k[1])
            i += 1
        elif k[0] == 'mpg':
            j = i + 1
            while j < len(stream) and stream[j][0] == 'ins':
                j += 1
            n = j - i - 1
            assert 1 <= n <= 256
            out += struct.pack('<I', 0x4a000000 | ((n & 0xff) << 16) | k[1])
            for q in range(n):
                lo, up = vu1.encode(stream[i + 1 + q][1], k[1] + q)
                out += struct.pack('<2I', lo, up)
            i = j
        else:
            raise ValueError('an instruction outside an mpg block: %s' % (k,))
    return bytes(out)


def check(verbose=True):
    """-> [(address, size)] of the programs that assemble to the image's bytes"""
    d = image()
    ok = []
    bad = []
    for fn in sorted(os.listdir(VU_DIR)):
        if not fn.endswith('.vsm'):
            continue
        a, b, syms = assemble(os.path.join(VU_DIR, fn))
        if d[a - LO:a - LO + len(b)] == b:
            ok.append((a, len(b)))
        else:
            bad.append(fn)
    if verbose:
        print('programs %d, exact %d (%d bytes)%s' % (len(ok) + len(bad), len(ok), sum(x[1] for x in ok),
                                                    ('; differ: ' + ' '.join(bad)) if bad else ''))
    return ok


if __name__ == '__main__':
    {'dis': dis, 'check': check}[sys.argv[1]]()
