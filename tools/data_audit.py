#!/usr/bin/env python3
"""data_audit.py [OBJ_DIR]: how much of the original's data the curated objects reproduce.
(1) objects with an address comment (name ...; /* 0xADDR) placed in an initialised data section: their bytes
    against the image at ADDR (relocated words masked);
(2) every unrelocated literal/constant section (strings, float pools, tables): present in the image or not;
(3) coverage of the data region 0x3b5630-0x460f80 without .init (0x44c100-0x451670, tools/sinit_baseline.py):
    the uncovered nonzero runs classified (pointer table, VU microcode, strings, numeric) with the TUs whose
    code references them. Writes config/data_audit.csv; OBJ_DIR (default build/obj) must hold <TU>.o
    from a curated_baseline.py run."""
import bisect
import collections
import csv
import os
import re
import struct
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import build

OBJ_DIR = sys.argv[1] if len(sys.argv) > 1 else 'build/obj'
ELF = build.load_elf() if os.path.isfile(build.ELF_PATH) else None      # link_map.py works without it
LO, HI = 0x3b5630, 0x460f80
INIT = (0x44c100, 0x451670)
CODE = (0x100000, 0x3b5630)
SKIP = ('.text', '.init', '.ctor', '.ctors', '.dtors', '.mwcats', '.comment', '.rel', '.symtab', '.strtab',
        '.shstrtab', '.bss', '.sbss', '.debug', '.line')
DEF = re.compile(r'^(?:static\s+|const\s+|volatile\s+)*[A-Za-z_][\w\s\*<>:,]*?\b(\w+)\s*(?:\[[^\]]*\])*\s*'
                 r'(?:\([^;]*\))?\s*(?:=[^;]*)?;[ \t]*/\*\s*(?:DAT_)?0x([0-9a-fA-F]{8})', re.M)
DEF2 = re.compile(r'^(?:static\s+|const\s+|volatile\s+)*[A-Za-z_][\w\s\*<>:,]*?\b(\w+)\s*(?:\[[^\]]*\])*\s*=\s*\{[ \t]*'
                  r'/\*\s*(?:DAT_)?0x([0-9a-fA-F]{8})', re.M)
MEMOPS = {0x09, 0x20, 0x21, 0x23, 0x24, 0x25, 0x27, 0x28, 0x29, 0x2b, 0x31, 0x35, 0x37, 0x39, 0x3d, 0x3f,
          0x1e, 0x1f, 0x36, 0x3e}


def parse(obj):
    f = open(obj, 'rb').read()
    shoff = struct.unpack_from('<I', f, 0x20)[0]
    shentsize, shnum, shstrndx = struct.unpack_from('<HHH', f, 0x2e)
    secs = [struct.unpack_from('<IIIIIIIIII', f, shoff + i * shentsize) for i in range(shnum)]

    def nm(off, tab):
        s = f[tab[4] + off:]
        return s[:s.index(b'\0')].decode('latin-1')
    names = [nm(s[0], secs[shstrndx]) for s in secs]
    syms = {}
    symlist = []
    for symtab in [s for s in secs if s[1] == 2]:
        strtab = secs[symtab[6]]
        for j in range(0, symtab[5], 16):
            st_name, st_value, st_size, st_info, st_other, st_shndx = struct.unpack_from('<IIIBBH', f, symtab[4] + j)
            symlist.append(nm(st_name, strtab) or ('@sec%d+%d' % (st_shndx, st_value)))
            if st_shndx and st_shndx < len(names):
                syms.setdefault(nm(st_name, strtab), (st_shndx, st_value, st_size))
    relocs = collections.defaultdict(set)
    targets = collections.defaultdict(dict)
    for s in secs:
        if s[1] == 9:
            for k in range(0, s[5], 8):
                off, info = struct.unpack_from('<II', f, s[4] + k)
                relocs[s[7]].add(off & ~3)
                if (info & 0xff) == 2 and (info >> 8) < len(symlist):
                    targets[s[7]][off] = symlist[info >> 8]
    parse.targets = targets
    return f, secs, names, syms, relocs


ADDR = re.compile(r'\b(\w+)\s*(?:\[[^\]]*\])*\s*(?:\([^;{]*\))?\s*(?:=[^;]*)?;[ \t]*/\*\s*(?:DAT_|FUN_)?0x([0-9a-fA-F]{8})')


def address_map(base):
    """symbol -> address: the baseline's functions, the names with an address comment in the curated sources and
    headers, through config/symbol_aliases.csv"""
    known = {}
    for a, n, tu, name in base:
        known[name] = a
    for d in ('include/curated', 'src/curated'):
        for fn in os.listdir(d):
            if fn.endswith(('.h', '.cpp')):
                text = open(os.path.join(d, fn), errors='replace').read()
                for m in list(ADDR.finditer(text)) + list(DEF2.finditer(text)):
                    known.setdefault(m.group(1), int(m.group(2), 16))
    alias = {}
    for r in csv.reader(open('config/symbol_aliases.csv')):
        if len(r) > 1 and r[0] != 'symbol':
            alias[r[0]] = r[1]

    def resolve(sym, local=None):
        sym = alias.get(sym, sym)
        if local and sym in local:
            return local[sym]
        if sym in known:
            return known[sym]
        b = sym[:sym.index('__F')] if '__F' in sym else sym
        return known.get(b)
    return resolve


def code_refs(fns, code):
    """data address -> TUs whose code builds it (lui + offset)"""
    refs = collections.defaultdict(set)
    for a, n, tu in fns:
        if a + n > CODE[1]:
            continue
        h = {}
        for i in range(a, a + n, 4):
            w = struct.unpack_from('<I', code, i - CODE[0])[0]
            op = w >> 26
            rs = (w >> 21) & 31
            rt = (w >> 16) & 31
            imm = w & 0xffff
            simm = imm - 0x10000 if imm & 0x8000 else imm
            if op == 0x0f:
                h[rt] = imm << 16
            elif op in MEMOPS and h.get(rs) is not None:
                refs[h[rs] + simm].add(tu)
    return refs


def classify(b, starts):
    n = len(b)
    words = [struct.unpack_from('<I', b, j)[0] for j in range(0, n - 3, 4)]
    ptr = sum(1 for w in words if CODE[0] <= w < HI or w == 0)
    fn = sum(1 for w in words if w in starts)
    dp = sum(1 for w in words if LO <= w < HI)
    txt = sum(1 for c in b if 32 <= c < 127 or c in (0, 9, 10, 13))
    vu = b.count(b'\xff\x02\x00') + b.count(b'\x00\x00\x00J') + b.count(b'\x00\x00\x00I')
    if words and ptr > 0.8 * len(words):
        return 'vtables' if fn > dp else 'data_pointers'
    if txt > 0.7 * n and dp and dp * 16 < n:
        return 'rtti_names'
    if txt > 0.9 * n:
        return 'strings'
    if n > 512 and vu * 64 > n:
        return 'vu_microcode'
    return 'numeric'


def main():
    data = bytes(build.extract_elf_bytes(ELF, LO, HI - LO))
    code = bytes(build.extract_elf_bytes(ELF, CODE[0], CODE[1] - CODE[0]))
    rows = []
    cov = bytearray(HI - LO)
    for k in range(INIT[0] - LO, INIT[1] - LO):
        cov[k] = 1
    base = sorted((int(r[2], 16), int(r[3]), r[0]) for r in csv.reader(open('config/curated_baseline.csv'))
                  if r and r[0] != 'tu')
    tus = sorted({b[2] for b in base})
    # data-only TUs (no code, so not in the baseline): compiled here with the baseline's flags
    if os.path.exists('config/data_only_tus.txt'):
        import subprocess
        cb = {'__file__': os.path.abspath('tools/curated_baseline.py'), '__name__': 'cb'}
        exec(compile(open('tools/curated_baseline.py').read().split("\nhdr = re.compile")[0], 'cb', 'exec'), cb)
        for tu in open('config/data_only_tus.txt').read().split():
            if os.path.exists('src/curated/%s.cpp' % tu):
                subprocess.run([build.WIBO, cb['MWCC']] + cb['FLAGS'] + ['src/curated/%s.cpp' % tu, '-o',
                               os.path.join(OBJ_DIR, tu + '.o')], capture_output=True)
                tus.append(tu)
    resolve = address_map([(int(r[2], 16), int(r[3]), r[0], r[1]) for r in csv.reader(open('config/curated_baseline.csv'))
                           if r and r[0] != 'tu'])
    nrel_unknown = [0]
    njt = [0, 0]
    nobj = nobj_ok = nlit = nlit_ok = 0
    for tu in tus:
        obj = os.path.join(OBJ_DIR, tu + '.o')
        if not os.path.exists(obj):
            continue
        f, secs, names, syms, relocs = parse(obj)
        srcp = 'src/curated/%s.cpp' % tu
        if os.path.exists(srcp):
            text = open(srcp, errors='replace').read()
            local = {}
            for m in list(ADDR.finditer(text)) + list(DEF2.finditer(text)):
                local.setdefault(m.group(1), int(m.group(2), 16))
            for m in list(DEF.finditer(text)) + list(DEF2.finditer(text)):
                if m.group(0).lstrip().startswith('extern'):
                    continue
                s = syms.get(m.group(1))
                a = int(m.group(2), 16)
                if not s or not (LO <= a < HI) or not s[2] or names[s[0]].startswith(SKIP):
                    continue
                sec = secs[s[0]]
                b = f[sec[4] + s[1]: sec[4] + s[1] + s[2]]
                bad = sum(1 for k in range(0, len(b), 4)
                          if b[k:k + 4] != data[a - LO + k:a - LO + k + len(b[k:k + 4])]
                          and (s[1] + k) not in relocs.get(s[0], ()))
                # relocated words: the target symbol's address + the addend against the image's word
                rbad = runknown = 0
                tg = parse.targets.get(s[0], {})
                for k in range(0, len(b) - 3, 4):
                    t = tg.get(s[1] + k)
                    if t is None:
                        continue
                    ta = resolve(t, local)
                    loc = None
                    if ta is None and t.startswith('@sec'):
                        si, sv = t[4:].split('+')
                        loc = (int(si), int(sv))
                    elif ta is None and t in syms and not names[syms[t][0]].startswith(('.text', '.init')):
                        loc = syms[t][:2]
                    if loc is not None:
                        # an object of ours defined there (bss, or a static reached through its section): by name
                        off0 = loc[1] + (struct.unpack_from('<I', b, k)[0] if t.startswith('@sec') else 0)
                        named = [n for n, v in syms.items() if v[0] == loc[0] and v[1] == off0 and not n.startswith('@')
                                 and resolve(n, local) is not None]
                        if named:
                            ta = resolve(named[0], local)
                            if t.startswith('@sec'):
                                # the addend already reaches the object: the word must be its address
                                ta -= struct.unpack_from('<I', b, k)[0]
                            loc = None
                        elif secs[loc[0]][1] == 8:
                            loc = None
                    if loc is not None:
                        # a literal of ours: the image's pointer must point at the same bytes (up to its NUL)
                        lsec = secs[loc[0]]
                        off = loc[1] + struct.unpack_from('<I', b, k)[0]
                        lit = f[lsec[4] + off:lsec[4] + lsec[5]]
                        if b'\0' in lit:
                            lit = lit[:lit.index(b'\0') + 1]
                        p = struct.unpack_from('<I', data, a - LO + k)[0]
                        if not lit or not (LO <= p < HI) or data[p - LO:p - LO + len(lit)] != lit:
                            rbad += 1
                        continue
                    if ta is None:
                        runknown += 1
                    elif (ta + struct.unpack_from('<I', b, k)[0]) & 0xffffffff != struct.unpack_from('<I', data, a - LO + k)[0]:
                        rbad += 1
                nobj += 1
                if bad == 0 and rbad == 0:
                    nobj_ok += 1
                    nrel_unknown[0] += runknown
                    for k in range(len(b)):
                        cov[a - LO + k] = 1
                else:
                    rows.append([tu, 'object', m.group(1), '0x%08x' % a, len(b), 'differs',
                                 '%d words, %d relocated words to other targets' % (bad, rbad)])
        multi = []
        uniq = []
        for i, (sec, name) in enumerate(zip(secs, names)):
            if not name or name.startswith(SKIP) or sec[1] != 1 or not (sec[2] & 2) or sec[5] == 0 or relocs.get(i):
                continue
            b = f[sec[4]:sec[4] + sec[5]]
            nlit += 1
            k = data.find(b)
            if k >= 0 or b in code:
                nlit_ok += 1
                if k >= 0 and data.find(b, k + 1) < 0:
                    uniq.append(k)
                    for j in range(len(b)):
                        cov[k + j] = 1
                elif k >= 0:
                    multi.append(b)
            else:
                rows.append([tu, 'literal', name, '', len(b), 'not_in_image', repr(b[:40])])
        # a literal found several times: the occurrence nearest the TU's unique ones (its .rodata is contiguous)
        if uniq:
            mid = sorted(uniq)[len(uniq) // 2]
            for b in multi:
                best = None
                k = data.find(b)
                while k >= 0:
                    if best is None or abs(k - mid) < abs(best - mid):
                        best = k
                    k = data.find(b, k + 1)
                if abs(best - mid) < 0x4000:
                    for j in range(len(b)):
                        cov[best + j] = 1
        # jump tables: sections whose every word relocates into our code - each entry the original address of
        # the function holding that label plus the label's offset in it, the table then looked up in the image
        tg = parse.targets
        fnsyms = [(v[0], v[1], v[2], n) for n, v in syms.items() if v[2] and names[v[0]].startswith('.text')]
        for i, (sec, name) in enumerate(zip(secs, names)):
            if not name or name.startswith(SKIP) or sec[1] != 1 or not (sec[2] & 2) or sec[5] == 0 \
                    or not relocs.get(i) or sec[5] % 4:
                continue
            ent = tg.get(i, {})
            if len(ent) != sec[5] // 4:
                continue
            words = []
            for off in range(0, sec[5], 4):
                t = ent.get(off)
                add = struct.unpack_from('<I', f, sec[4] + off)[0]
                if t is None:
                    break
                if t.startswith('@sec'):
                    si, sv = t[4:].split('+')
                    si = int(si)
                    lab = int(sv) + add
                    if not names[si].startswith('.text'):
                        break
                    fs = [x for x in fnsyms if x[0] == si and x[1] <= lab < x[1] + x[2]]
                    fa = resolve(fs[0][3]) if fs else None
                    if fa is None:
                        break
                    words.append(fa + lab - fs[0][1])
                else:
                    # a label inside a function: the function's symbol plus its offset
                    fa = resolve(t)
                    if fa is None or not (CODE[0] <= fa < CODE[1]):
                        break
                    words.append(fa + add)
            else:
                njt[0] += 1
                pat = struct.pack('<%dI' % len(words), *words)
                k = data.find(pat)
                if k >= 0:
                    njt[1] += 1
                    for j in range(len(pat)):
                        cov[k + j] = 1
                else:
                    rows.append([tu, 'jump_table', name, '', sec[5], 'not_in_image', ' '.join('%x' % w for w in words[:6])])
    # the VU1 microprograms (src/vu/*.vsm, tools/vu1asm.py): the ones that assemble to the image's bytes
    nvu = [0, 0]
    try:
        import vu1asm
        for va, vn in vu1asm.check(verbose=False):
            nvu[0] += 1
            nvu[1] += vn
            for j in range(vn):
                cov[va - LO + j] = 1
    except ImportError:
        pass
    refs = code_refs(base, code)
    rkeys = sorted(refs)
    runs = []
    k = 0
    while k < HI - LO:
        if not cov[k] and data[k]:
            s = k
            gap = 0
            while k < HI - LO and not cov[k] and gap < 16:
                gap = gap + 1 if data[k] == 0 else 0
                k += 1
            runs.append((LO + s, k - s - gap))
        else:
            k += 1
    starts = {b[0] for b in base}
    for r in csv.reader(open('config/functions.csv')):
        if len(r) > 1 and r[1].strip().startswith('0x'):
            starts.add(int(r[1], 16))
    kinds = collections.Counter()
    for a, n in runs:
        kind = classify(data[a - LO:a - LO + n], starts)
        i0 = bisect.bisect_left(rkeys, a)
        i1 = bisect.bisect_left(rkeys, a + n)
        who = sorted({t for r in rkeys[i0:i1] for t in refs[r]})
        kinds[kind] += n
        rows.append(['', 'uncovered', kind, '0x%08x' % a, n, ' '.join(who[:6]), ''])
    with open('config/data_audit.csv', 'w', newline='') as o:
        w = csv.writer(o, lineterminator='\n')
        w.writerow(['tu', 'item', 'name', 'address', 'size', 'status', 'detail'])
        w.writerows(rows)
    print('objects with an address: %d, exact %d (relocated words with an unknown target: %d); literals: %d, in '
          'the image %d; jump tables: %d, in the image %d; VU1 microprograms exact: %d (%d bytes)'
          % (nobj, nobj_ok, nrel_unknown[0], nlit, nlit_ok, njt[0], njt[1], nvu[0], nvu[1]))
    tot = HI - LO - (INIT[1] - INIT[0])
    c = sum(cov) - (INIT[1] - INIT[0])
    print('data region without .init: %d B, covered %d (%.1f%%); uncovered nonzero by kind: %s'
          % (tot, c, 100.0 * c / tot, dict(kinds)))


main()
