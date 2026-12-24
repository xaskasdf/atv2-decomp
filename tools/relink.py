#!/usr/bin/env python3
"""relink.py - link the curated objects' functions at their original addresses and compare whole bytes.

    python3 tools/relink.py check [OBJ_DIR]      every curated function linked; config/relink.csv

Each function of a compiled TU (OBJ_DIR/<TU>.o, from tools/curated_baseline.py) is placed at its address in the
image and its relocations applied for real (R_MIPS_26, HI16/LO16 pairs, GPREL16, 32), with no masking:
  - a symbol defined elsewhere: its original address (the baseline's functions, the address comments of the
    curated sources and headers, config/symbol_aliases.csv - tools/data_audit.py's map);
  - a function of the same object (or a label inside one): that function's original address + the offset;
  - the TU's own data: a named object by its address comment, a literal (string, float pool) by where its bytes
    sit in the image (unique, else the occurrence nearest the TU's other literals), a jump table by its resolved
    words.
The status per function: linked_exact (every byte the original's), differs (the words that differ), or
unresolved (a relocation whose target is unknown - the list of what the source does not name yet)."""
import bisect
import collections
import csv
import os
import re
import struct
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
_src = open('tools/data_audit.py').read().replace('\nmain()\n', '\n')
DA = {'__file__': os.path.abspath('tools/data_audit.py')}
exec(compile(_src, 'data_audit', 'exec'), DA)
build = DA['build']
ELF = DA['ELF']
LO, HI = 0x3b5630, 0x460f80
DATA_LO = 0x4044a0          # the end of the VU microcode: .data, .rodata, .sdata follow
GPREL = re.compile(r'\b(\w+)\s*(?:\[[^\]]*\])*\s*(?:=[^;]*)?;[ \t]*/\*\s*gp([+-])0x([0-9a-fA-F]+)')   # /* gp-0x7fe8 */
# an attribute or alignment macro before the ';' (SIF_ALIGNED, __attribute__((aligned(16)))), and DAT_00408350
# with no 0x
_HEX = r'/\*\s*(?:(?:DAT_|FUN_)(?:0x)?|0x)([0-9a-fA-F]{8})'
ATTR = re.compile(r'\b(\w+)\s*(?:\[[^\]]*\])*(?:\s+[A-Z_][A-Z0-9_]*|\s*__attribute__\s*\(\(.*?\)\))*\s*(?:=[^;]*)?;[ \t]*'
                  + _HEX)
# a pointer to function: void (*g_netPacketHandler)(void);   /* 0x004acaf8 */
FPTR = re.compile(r'\(\s*\*\s*(\w+)\s*\)\s*\([^;]*\)\s*(?:=[^;]*)?;[ \t]*' + _HEX)
GP = 0x468ef0
# several statics in one declaration with one address: static V4 s_v0, s_v1, s_v2;   /* 0x00462730.. guarded */
LIST = re.compile(r'^\s*static\s+(?:const\s+|volatile\s+)*[A-Za-z_][\w:<>]*\s+([*\w\[\]\s]+(?:,[*\w\[\]\s]+)+);[ \t]*'
                  r'/\*\s*0x([0-9a-fA-F]{8})')


def s16(v):
    return v - 0x10000 if v & 0x8000 else v


class TU:
    def __init__(self, name, obj, resolve, data, code_lo):
        self.name = name
        self.f, self.secs, self.names, self.syms, self.relocs = DA['parse'](obj)
        f, secs = self.f, self.secs
        self.symlist = []
        for st in [s for s in secs if s[1] == 2]:
            strtab = secs[st[6]]
            for j in range(0, st[5], 16):
                st_name, st_value, st_size, st_info, st_other, st_shndx = struct.unpack_from('<IIIBBH', f, st[4] + j)
                s = f[strtab[4] + st_name:]
                self.symlist.append((s[:s.index(b'\0')].decode('latin-1'), st_shndx, st_value, st_size, st_info >> 4))
        self.rel = collections.defaultdict(list)
        for s in secs:
            if s[1] == 9:
                for k in range(0, s[5], 8):
                    off, info = struct.unpack_from('<II', f, s[4] + k)
                    self.rel[s[7]].append((off, info & 0xff, info >> 8))
        self.resolve = resolve
        self.data = data
        p = 'src/curated/%s.cpp' % name
        text = open(p, errors='replace').read() if os.path.exists(p) else ''
        self.local = {}
        self.local_fn = {}        # (function, static's name) -> address: a name several functions reuse
        # line by line: the regexes' [^;{]* would otherwise run across lines from an earlier macro or call
        owner = None
        for line in text.splitlines():
            if line[:1].isalpha() and '(' in line and not line.rstrip().endswith(';') and \
                    '=' not in line.split('(')[0] and not line.startswith(('typedef', 'extern', 'struct', 'class')):
                owner = (re.findall(r'(\w+)\s*\(', line) or [owner])[0]
            m = LIST.search(line)
            if m:
                self.place_list([re.match(r'[\s*]*(\w+)', x).group(1) for x in m.group(1).split(',')],
                                int(m.group(2), 16), owner if line[:1].isspace() else None)
                continue
            for rx in (FPTR, ATTR, DA['DEF2'], GPREL, DA['ADDR']):     # specific first: ADDR would take a macro name
                m = rx.search(line)
                if m:
                    a = int(m.group(2), 16) if rx is not GPREL else \
                        GP + (int(m.group(3), 16) if m.group(2) == '+' else -int(m.group(3), 16))
                    self.local.setdefault(m.group(1), a)
                    if line[:1].isspace() and owner:
                        self.local_fn.setdefault((owner, m.group(1)), []).append(a)
                    break
        self.cur_fn = None
        self.inferred = 0         # guard variables placed from the original's instruction
        self.by_ref = 0           # repeated literals placed at the copy the original reaches
        self.guard_at = {}        # compiler-made guard symbol -> the address an instruction of the same kind gave
        self.suggest = []         # (unresolved symbol, function, the address the original's same-kind instruction gives)
        self.ambiguous = {}       # literal section -> bytes, while several identical copies are candidates
        self.tables = {}          # placed table of pointers to repeated literals -> its words (by_reference may move it)
        self.own_tables = 0       # jump tables of non-exact functions placed at the original table of that function
        self.func_addr = {}       # (section, value) -> original address of a function of ours
        self.sec_addr = {}        # data section -> original address (literals, jump tables)
        self.code_lo = code_lo

    def place_list(self, names, addr, owner):
        """a declarator list's names from its one address on, in the object's sizes: each on 8 bytes or its section's
        alignment, as the image lays consecutive statics out (630 of the 661 pairs with an address each; the others
        have a gap). A small-data or unknown size stops it: the names after it stay unresolved."""
        for k, n in enumerate(names):
            self.local.setdefault(n, addr)
            if owner:
                self.local_fn.setdefault((owner, n), []).append(addr)
            sz = {(s[3], self.secs[s[1]][8]) for s in self.symlist if s[0].split('$')[0] == n and s[3] and
                  0 < s[1] < len(self.secs) and not self.names[s[1]].startswith('.s')}
            nxt = {(x[3], self.secs[x[1]][8]) for x in self.symlist if k + 1 < len(names) and
                   x[0].split('$')[0] == names[k + 1] and x[3] and 0 < x[1] < len(self.secs)}
            if len(sz) != 1 or len(nxt) != 1:
                return
            al = max(8, next(iter(nxt))[1])
            addr = (addr + next(iter(sz))[0] + al - 1) & -al

    def place_functions(self, base_rows):
        """our function symbols -> their baseline address"""
        by_name = {r[1]: r for r in base_rows}
        out = []
        for n, shndx, value, size, bind in self.symlist:
            if not size or not shndx or shndx >= len(self.names) or not self.names[shndx].startswith('.text'):
                continue
            b = n.split('__F')[0] if '__F' in n else n
            r = by_name.get(b)
            if r is None:
                a = self.resolve(n, self.local)
                if a is None:
                    continue
                r = (self.name, b, '0x%x' % a, str(size), '', '', '', '')
            self.func_addr[(shndx, value)] = (int(r[2], 16), size, b)
            out.append((shndx, value, size, b, int(r[2], 16), int(r[3])))
        return out

    def place_data(self):
        """literal sections by content, jump tables by their resolved words"""
        f, secs, names, d = self.f, self.secs, self.names, self.data
        start = DATA_LO - LO                         # literals live after the VU microcode

        def occurrences(b, al, lo=start, hi=None, cap=4):
            out = []
            k = d.find(b, lo, hi)
            while k >= 0 and len(out) < cap:
                if (LO + k) % al == 0:
                    out.append(k)
                k = d.find(b, k + 1, hi)
            return out
        lits = []
        for i, (sec, name) in enumerate(zip(secs, names)):
            if not name or name.startswith(DA['SKIP']) or sec[1] != 1 or not (sec[2] & 2) or sec[5] == 0:
                continue
            if self.relocs.get(i):
                continue
            b = f[sec[4]:sec[4] + sec[5]]
            # the image puts nearly every literal on 8 bytes, whatever the section asks; else its own alignment
            al = max(sec[8], 8) if occurrences(b, max(sec[8], 8), cap=1) else max(sec[8], 1)
            lits.append((i, b, al))
        # a TU's literals are laid out in the object's section order: anchor the ones that occur once, place
        # each repeated one at its first occurrence after the previous literal (before the next anchor)
        anchor = {}
        for i, b, al in lits:
            occ = occurrences(b, al, cap=2)
            if len(occ) == 1:
                anchor[i] = occ[0]
        prev = None
        for n, (i, b, al) in enumerate(lits):
            if i in anchor:
                k = anchor[i]
            else:
                self.ambiguous[i] = b
                nxt = next((anchor[j] for j, _, _ in lits[n + 1:] if j in anchor), None)
                lo = prev if prev is not None else start
                occ = occurrences(b, al, lo, nxt + 1 if nxt is not None and nxt >= lo else None, cap=1)
                if not occ:
                    occ = occurrences(b, al, start, cap=1)
                if not occ:
                    continue
                k = occ[0]
            self.sec_addr[i] = LO + k
            prev = k + len(b)
        # unnamed relocated data: jump tables (every word a label of one of our functions) and the initializers
        # of local aggregates (arrays of pointers to our literals). Each word resolved; a word reaching a repeated
        # literal accepts any copy holding the same bytes; the section found where its words all hold.
        named = {s[1] for s in self.symlist if s[0] and not s[0].startswith('@') and s[1]}
        for i, (sec, name) in enumerate(zip(secs, names)):
            if not self.relocs.get(i) or sec[1] != 1 or name.startswith(DA['SKIP']) or sec[5] % 4 or \
                    i in self.sec_addr or (i in named and any(s[0] in self.local for s in self.symlist if s[1] == i)):
                continue
            raw = list(struct.unpack_from('<%dI' % (sec[5] // 4), f, sec[4]))
            want = [('exact', w) for w in raw]          # words with no relocation stay as they are
            ok = True
            for off, typ, sx in sorted(self.rel[i]):
                if typ != 2 or off % 4:
                    ok = False
                    break
                t = self.sym_addr(sx, raw[off // 4])
                if t is None:
                    ok = False
                    break
                lit = self.ambiguous.get(self.symlist[sx][1])
                if lit is not None:
                    want[off // 4] = ('lit', lit, t - self.sec_addr[self.symlist[sx][1]], self.symlist[sx][1])
                else:
                    want[off // 4] = ('exact', t)
            if not ok:
                continue
            exact = [(j, w[1]) for j, w in enumerate(want) if w[0] == 'exact' and w[1]]
            if exact:
                anchors = [exact[0]]
            else:
                # every word reaches a repeated literal: anchor on the copies of the first one
                j0 = 0
                w = want[0]
                anchors = []
                k = d.find(w[1], start)
                while k >= 0 and len(anchors) < 64:
                    anchors.append((0, LO + k + w[2]))
                    k = d.find(w[1], k + 1)
            found = None
            for j0, w0 in anchors:
                k = d.find(struct.pack('<I', w0))
                while k >= 0 and found is None:
                    s0 = k - 4 * j0
                    if s0 >= 0 and (LO + s0) % 4 == 0 and self.table_holds(want, s0):
                        found = s0
                    k = d.find(struct.pack('<I', w0), k + 1)
                if found is not None:
                    break
            if found is not None:
                self.place_table(i, want, found)
                if any(w[0] == 'lit' for w in want):
                    self.tables[i] = want         # another copy may be the one the original's code reaches

    def table_holds(self, want, s0):
        """the image at offset s0 holds a table whose words are these (an exact value, or a pointer to bytes)"""
        d = self.data
        if s0 + 4 * len(want) > len(d):
            return False
        for j, w in enumerate(want):
            v = struct.unpack_from('<I', d, s0 + 4 * j)[0]
            if w[0] == 'exact':
                if v != w[1]:
                    return False
            else:
                base = v - w[2]
                if not (LO <= base and d[base - LO:base - LO + len(w[1])] == w[1]):
                    return False
        return True

    def place_table(self, i, want, s0):
        self.sec_addr[i] = LO + s0
        for j, w in enumerate(want):
            if w[0] == 'lit':
                self.sec_addr[w[3]] = struct.unpack_from('<I', self.data, s0 + 4 * j)[0] - w[2]

    def by_reference(self, sx, tgt, otgt):
        """a repeated literal (several identical copies in the image): the copy the original's instruction
        reaches, when it holds our bytes; the section keeps that place for its other references. The same for a
        table of pointers to repeated literals (a local aggregate's initializer)."""
        n, shndx, value, size, bind = self.symlist[sx]
        if otgt is None or tgt == otgt:
            return tgt
        want = self.tables.get(shndx)
        if want is not None:
            s0 = otgt - (tgt - self.sec_addr[shndx]) - LO
            if s0 >= 0 and s0 % 4 == (self.sec_addr[shndx] - LO) % 4 and self.table_holds(want, s0):
                self.place_table(shndx, want, s0)
                del self.tables[shndx]
                self.by_ref += 1
                return otgt
            return tgt
        b = self.ambiguous.get(shndx)
        if b is None:
            return tgt
        base = otgt - (tgt - self.sec_addr[shndx])
        if LO <= base and self.data[base - LO: base - LO + len(b)] == b:
            self.sec_addr[shndx] = base
            del self.ambiguous[shndx]
            self.by_ref += 1
            return otgt
        return tgt

    def sym_addr(self, sx, addend, data_ok=True):
        """the original address the relocation against symbol sx with this addend reaches, or None"""
        n, shndx, value, size, bind = self.symlist[sx]
        names = self.names
        if n == '_gp':
            return (GP + addend) & 0xffffffff
        if shndx == 0:
            a = self.resolve(n, self.local)
            return None if a is None else (a + addend) & 0xffffffff
        if shndx >= len(names):
            # COMMON / ABS (MWCC's statics with a constructor): by name
            base = n.split('$')[0] if '$' in n else n
            if base in self.local:
                return (self.local[base] + addend) & 0xffffffff
            a = self.resolve(n, self.local)
            return None if a is None else (a + addend) & 0xffffffff
        sec = names[shndx]
        if sec.startswith('.text'):
            off = value + addend
            # the function holding that offset
            best = None
            for (si, v), (fa, fs, fn) in self.func_addr.items():
                if si == shndx and v <= off < v + max(fs, 4):
                    best = fa + off - v
            if best is None and n:
                a = self.resolve(n, self.local)
                if a is not None:
                    best = a + addend
            return best
        if not data_ok:
            return None
        # our data: a named object by its comment (a function's static: name$localstaticN$Func), else the
        # section's place
        base = n.split('$')[0] if '$' in n else n
        if '$' in n:
            # a function's static: the comment inside that function (an inline's: named in the symbol)
            fn = n.split('$')[2].split('__F')[0] if '$localstatic' in n else self.cur_fn
            cands = self.local_fn.get((fn, base))
            if cands:
                # several blocks of one function declaring the same name: MWCC numbers them in source order
                same = sorted({s[0] for s in self.symlist if s[0].split('$')[0] == base and '$' in s[0]
                               and s[0].split('$')[1].isdigit()}, key=lambda s: int(s.split('$')[1]))
                k = same.index(n) if len(cands) > 1 and n in same and len(same) == len(cands) else 0
                return (cands[k] + addend) & 0xffffffff
        if base and not base.startswith('@') and base in self.local:
            return (self.local[base] + addend) & 0xffffffff
        if n and not n.startswith('@') and bind != 0:
            a = self.resolve(n, self.local)
            if a is not None:
                return (a + addend) & 0xffffffff
        if shndx in self.sec_addr:
            return (self.sec_addr[shndx] + value + addend) & 0xffffffff
        return None

    def link_function(self, shndx, value, size, addr, orig=None):
        """-> (bytes, [unresolved symbol names]); a compiler-made guard (init$...) the source cannot name takes
        the original's target (self.inferred counts them)"""
        sec = self.secs[shndx]
        self.cur_fn = self.func_addr.get((shndx, value), (0, 0, None))[2]
        b = bytearray(self.f[sec[4] + value: sec[4] + value + size])
        unres = []
        ow = (lambda o: struct.unpack_from('<I', orig, o)[0] if orig and o + 4 <= len(orig) else None)

        def same_kind(o):
            """the original's instruction at o is ours up to the relocated immediate (opcode, rs, rt): only then
            does its immediate name the same object - in a function whose code differs it may be another one"""
            a = ow(o)
            return a is not None and (a >> 16) == (struct.unpack_from('<I', b, o)[0] >> 16)

        def guard(sx):
            n = self.symlist[sx][0]
            sec = self.secs[self.symlist[sx][1]] if 0 < self.symlist[sx][1] < len(self.secs) else None
            return n.startswith('init$') or ('$' in n and n.split('$')[0] not in self.local) or \
                (n.startswith('@') and sec is not None and sec[1] == 8)        # an unnamed .bss temporary
        rels = sorted(r for r in self.rel[shndx] if value <= r[0] < value + size)
        # gp-relative guards in a function whose code differs: when the original touches exactly as many distinct
        # gp-relative bytes (lb/lbu/sb) as we have guards, and the order agrees with every guard already placed,
        # they map in order
        if orig:
            gp_seq = []
            for k in range(0, len(orig) - 3, 4):
                ww = struct.unpack_from('<I', orig, k)[0]
                if (ww >> 21) & 31 == 28 and (ww >> 26) in (0x20, 0x24, 0x28):
                    ga = (GP + s16(ww & 0xffff)) & 0xffffffff
                    if ga not in gp_seq:
                        gp_seq.append(ga)
            our_seq = []
            for off, typ, sx in rels:
                if typ == 7 and guard(sx) and self.symlist[sx][0] not in our_seq:
                    our_seq.append(self.symlist[sx][0])
            if our_seq and len(our_seq) == len(gp_seq) and \
                    all(self.guard_at.get(n, ga) == ga for n, ga in zip(our_seq, gp_seq)):
                for n, ga in zip(our_seq, gp_seq):
                    if n not in self.guard_at:
                        self.guard_at[n] = ga
                        self.inferred += 1
        pend = []                                   # HI16 relocations waiting for their LO16
        lo_done = {}                                # symbol -> the target of its last LO16
        for off, typ, sx in rels:
            o = off - value
            w = struct.unpack_from('<I', b, o)[0]
            P = addr + o
            if typ == 4:
                tgt = self.sym_addr(sx, (w & 0x3ffffff) << 2)
                if tgt is None:
                    unres.append(self.symlist[sx][0] or self.names[self.symlist[sx][1]])
                    if ow(o) is not None and (ow(o) >> 26) == (w >> 26):
                        self.suggest.append((self.symlist[sx][0], self.cur_fn,
                                             ((addr & 0xf0000000) | ((ow(o) & 0x3ffffff) << 2)) - ((w & 0x3ffffff) << 2)))
                    continue
                w = (w & 0xfc000000) | ((tgt >> 2) & 0x3ffffff)
                struct.pack_into('<I', b, o, w)
            elif typ == 5:
                pend.append((o, sx))
            elif typ == 6:
                ahl_lo = s16(w & 0xffff)
                his = [p for p in pend if p[1] == sx]
                ahi = (struct.unpack_from('<I', b, his[-1][0])[0] & 0xffff) if his else 0
                tgt = self.sym_addr(sx, ((ahi << 16) + ahl_lo) & 0xffffffff)
                if tgt is None and guard(sx):
                    tgt = self.guard_at.get(self.symlist[sx][0])
                if tgt is None and guard(sx) and his and same_kind(o) and same_kind(his[-1][0]):
                    tgt = (((ow(his[-1][0]) & 0xffff) << 16) + s16(ow(o) & 0xffff)) & 0xffffffff
                    self.guard_at[self.symlist[sx][0]] = tgt
                    self.inferred += 1
                if tgt is None and his and same_kind(o) and same_kind(his[-1][0]):
                    # our own jump table (its case order differs from the original's, so it is in no place of the
                    # image): it takes the original table's place when that has as many entries, all labels of
                    # this function - the table is this function's alone
                    tsec = self.symlist[sx][1]
                    ts = self.secs[tsec] if 0 < tsec < len(self.secs) else None
                    trel = self.rel.get(tsec, [])
                    if ts is not None and ts[1] == 1 and ts[5] and ts[5] % 4 == 0 and len(trel) == ts[5] // 4 and \
                            all(r[1] == 2 and self.symlist[r[2]][1] == shndx for r in trel):
                        otgt = (((ow(his[-1][0]) & 0xffff) << 16) + s16(ow(o) & 0xffff)) & 0xffffffff
                        base = otgt - ((ahi << 16) + ahl_lo) - self.symlist[sx][2]
                        if LO <= base and base + ts[5] <= HI and all(
                                addr <= struct.unpack_from('<I', self.data, base - LO + 4 * k)[0] < addr + size
                                for k in range(ts[5] // 4)):
                            self.sec_addr[tsec] = base
                            self.own_tables += 1
                            tgt = otgt
                if tgt is None:
                    unres.append(self.symlist[sx][0] or self.names[self.symlist[sx][1]])
                    if his and same_kind(o) and same_kind(his[-1][0]) and not guard(sx):
                        self.suggest.append((self.symlist[sx][0], self.cur_fn,
                                             ((((ow(his[-1][0]) & 0xffff) << 16) + s16(ow(o) & 0xffff))
                                              - ((ahi << 16) + ahl_lo)) & 0xffffffff))
                    pend = [p for p in pend if p[1] != sx]
                    continue
                if his and ow(o) is not None and ow(his[-1][0]) is not None:
                    tgt = self.by_reference(sx, tgt, (((ow(his[-1][0]) & 0xffff) << 16) + s16(ow(o) & 0xffff))
                                            & 0xffffffff)
                elif not his and ow(o) is not None:
                    # the lui after its use (in a loop's back-branch delay slot): the literal's copy is the one that
                    # later lui and this instruction reach in the original
                    ho = next((r[0] - value for r in rels if r[1] == 5 and r[2] == sx and r[0] > off), None)
                    if ho is not None and same_kind(o) and same_kind(ho):
                        tgt = self.by_reference(sx, tgt, (((ow(ho) & 0xffff) << 16) + s16(ow(o) & 0xffff)) & 0xffffffff)
                for ho, _ in his:
                    hw = struct.unpack_from('<I', b, ho)[0]
                    struct.pack_into('<I', b, ho, (hw & 0xffff0000) | (((tgt + 0x8000) >> 16) & 0xffff))
                struct.pack_into('<I', b, o, (w & 0xffff0000) | (tgt & 0xffff))
                pend = [p for p in pend if p[1] != sx]
                lo_done[sx] = tgt
            elif typ == 7:
                tgt = self.sym_addr(sx, s16(w & 0xffff))
                if tgt is None and guard(sx):
                    tgt = self.guard_at.get(self.symlist[sx][0])
                if tgt is None and guard(sx) and same_kind(o):
                    tgt = (GP + s16(ow(o) & 0xffff)) & 0xffffffff
                    self.guard_at[self.symlist[sx][0]] = tgt
                    self.inferred += 1
                if tgt is None:
                    unres.append(self.symlist[sx][0] or self.names[self.symlist[sx][1]])
                    if same_kind(o) and not guard(sx):
                        self.suggest.append((self.symlist[sx][0], self.cur_fn,
                                             (GP + s16(ow(o) & 0xffff) - s16(w & 0xffff)) & 0xffffffff))
                    continue
                if ow(o) is not None:
                    tgt = self.by_reference(sx, tgt, (GP + s16(ow(o) & 0xffff)) & 0xffffffff)
                struct.pack_into('<I', b, o, (w & 0xffff0000) | ((tgt - GP) & 0xffff))
            elif typ == 2:
                tgt = self.sym_addr(sx, w)
                if tgt is None:
                    unres.append(self.symlist[sx][0] or self.names[self.symlist[sx][1]])
                    continue
                struct.pack_into('<I', b, o, tgt)
            else:
                unres.append('reloc type %d' % typ)
        # a HI16 with no LO16 after it (a lui in a loop's back-branch delay slot: its LO16 sits at the loop head,
        # earlier in the function) takes the target of that symbol's last LO16
        for ho, sx in pend:
            tgt = lo_done.get(sx)
            if tgt is None:
                hw = struct.unpack_from('<I', b, ho)[0]
                tgt = self.sym_addr(sx, (hw & 0xffff) << 16)
            if tgt is None:
                unres.append(self.symlist[sx][0] or self.names[self.symlist[sx][1]])
                continue
            hw = struct.unpack_from('<I', b, ho)[0]
            struct.pack_into('<I', b, ho, (hw & 0xffff0000) | (((tgt + 0x8000) >> 16) & 0xffff))
        return bytes(b), unres


def symbol_map(rows):
    """the data_audit map plus every name config/functions.csv gives an address (the libraries')"""
    base = DA['address_map']([(int(r[2], 16), int(r[3]), r[0], r[1]) for r in rows])
    lib = collections.defaultdict(list)
    for r in csv.reader(open('config/functions.csv')):
        if len(r) > 1 and r[1].strip().startswith('0x'):
            lib[r[0].strip()].append(int(r[1], 16))
    # library functions the catalogue leaves as FUN_, named by the curated code's calls (exact functions)
    if os.path.exists('config/link_names.csv'):
        for r in csv.reader(l for l in open('config/link_names.csv') if not l.startswith('#')):
            if len(r) > 1 and r[1].strip().startswith('0x'):
                lib[r[0].strip()].insert(0, int(r[1], 16))
    SUFFIX = re.compile(r'_(00[0-9a-fA-F]{6})$')
    # the forms data_audit's map misreads (a pointer to function, an attribute before the ';', DAT_ comments,
    # gp-relative): for extern references by name
    extra = {}
    import glob
    for p in sorted(glob.glob('src/curated/*.cpp') + glob.glob('include/curated/*.h')):
        for line in open(p, errors='replace'):
            for rx in (FPTR, ATTR, GPREL):
                m = rx.search(line)
                if m:
                    extra.setdefault(m.group(1), int(m.group(2), 16) if rx is not GPREL else
                                     GP + (int(m.group(3), 16) if m.group(2) == '+' else -int(m.group(3), 16)))
                    break

    def resolve(sym, local=None):
        # a C name: the library's function of that name first (strcpy must not land on a same-named data label);
        # a C++ name: the game's own function first (fflush__FPv is PSXFileIO's, 0x33fc60), then the library's
        b = sym[:sym.index('__F')] if '__F' in sym else sym
        cands = lib.get(sym) or lib.get(b) or []
        libs = [a for a in cands if a >= LIB_LO]
        if libs and '__F' not in sym:
            return libs[0]
        a = base(sym, local)
        if a is not None:
            return a
        if cands:
            return cands[0]
        if b in extra:
            return extra[b]
        # a name that carries its address (g_vec_0048a2d0, MediusLib_003ac758)
        m = SUFFIX.search(b)
        return int(m.group(1), 16) if m else None
    return resolve


def link_one(t, shndx, value, size, addr, osize):
    """-> (status, linked bytes, detail, extra): linked_exact / differs / size_diff / unresolved"""
    linked, unres = t.link_function(shndx, value, size, addr, bytes(build.extract_elf_bytes(ELF, addr, size)))
    # our symbol may carry the alignment padding after the function (or the original's size may)
    if size > osize and linked[osize:] == bytes(size - osize):
        linked = linked[:osize]
    orig = bytes(build.extract_elf_bytes(ELF, addr, len(linked)))
    if len(linked) > osize and orig == linked:
        osize = len(linked)          # the catalogue's size was short (a delay slot)
    if unres:
        return 'unresolved', linked, ' '.join(sorted(set(unres)))[:200], unres
    if len(linked) != osize and not (len(linked) < osize and
                                     bytes(build.extract_elf_bytes(ELF, addr + len(linked), osize - len(linked))) ==
                                     bytes(osize - len(linked))):
        return 'size_diff', linked, '%d vs %d' % (len(linked), osize), None
    # each differing word: at a relocation (a target the source names differently) or code
    rel_offs = {r[0] - value for r in t.rel[shndx] if value <= r[0] < value + size}
    kinds = collections.Counter()
    for k in range(0, len(linked), 4):
        if linked[k:k + 4] == orig[k:k + 4]:
            continue
        a, c = struct.unpack_from('<I', orig, k)[0], struct.unpack_from('<I', linked, k)[0]
        kinds['reloc' if k in rel_offs else 'code'] += 1
    return ('linked_exact' if not kinds else 'differs'), linked, \
        ' '.join('%s:%d' % kv for kv in sorted(kinds.items())), kinds


def check(obj_dir):
    rows = [r for r in csv.reader(open('config/curated_baseline.csv')) if r and r[0] != 'tu']
    resolve = symbol_map(rows)
    data = bytes(build.extract_elf_bytes(ELF, LO, HI - LO))
    by_tu = collections.defaultdict(list)
    for r in rows:
        by_tu[r[0]].append(r)
    out = []
    tus_done = []
    kind_fns = collections.Counter()
    unres_all = collections.Counter()
    st = collections.Counter()
    only = set(filter(None, os.environ.get("RELINK_TUS", "").split(",")))
    for tu in sorted(by_tu):
        if only and tu not in only:
            continue
        obj = os.path.join(obj_dir, tu + '.o')
        if not os.path.exists(obj):
            continue
        t = TU(tu, obj, resolve, data, 0)
        fns = t.place_functions(by_tu[tu])
        t.place_data()
        status_of = {r[1]: r[5] for r in by_tu[tu]}
        tus_done.append(t)
        for shndx, value, size, name, addr, osize in fns:
            if name not in status_of:
                continue
            s, linked, det, extra = link_one(t, shndx, value, size, addr, osize)
            if s == 'unresolved':
                for u in set(extra):
                    unres_all[u] += 1
            elif s == 'differs':
                for kk in extra:
                    kind_fns[(status_of[name], kk)] += 1
            st[(status_of[name], s)] += 1
            out.append([tu, name, '0x%06x' % addr, size, status_of[name], s, det])
    with open(os.environ.get('RELINK_CSV', 'config/relink.csv'), 'w', newline='') as o:
        w = csv.writer(o, lineterminator='\n')
        w.writerow(['tu', 'function', 'address', 'size', 'baseline', 'linked', 'detail'])
        w.writerows(out)
    for k, v in sorted(st.items()):
        print(k, v)
    print('functions with differing words, by kind:', sorted(kind_fns.items()))
    print('guard variables placed from the original:', sum(x.inferred for x in tus_done))
    print('repeated literals placed by the original reference:', sum(x.by_ref for x in tus_done))
    print('jump tables of non-exact functions at their original table:', sum(x.own_tables for x in tus_done))
    print('unresolved symbols (by uses):', unres_all.most_common(40))
    # the addresses the original's same-kind instructions give the unresolved symbols: what the source should
    # name (an address comment on the declaration, a config/link_names.csv entry for a library function)
    sug = collections.defaultdict(lambda: collections.defaultdict(set))
    for t in tus_done:
        for name, fn, a in t.suggest:
            sug[(t.name, name)][a].add(fn)
    with open('config/relink_suggest.csv' if not only else 'build/relink_suggest_part.csv', 'w', newline='') as o:
        w = csv.writer(o, lineterminator='\n')
        w.writerow(['tu', 'symbol', 'address', 'functions', 'agree'])
        for (tu, name), addrs in sorted(sug.items()):
            for a, fns in sorted(addrs.items()):
                w.writerow([tu, name, '0x%08x' % a, ' '.join(sorted(f or '?' for f in fns)),
                            'yes' if len(addrs) == 1 else 'NO'])
    print('address suggestions for unresolved symbols:', len(sug), '(config/relink_suggest.csv)')


# provenance of every byte of the image
P_NONE, P_SRC, P_SRC_DIFF, P_LIB, P_ORIG_FN, P_GAP = range(6)
P_NAMES = ['zero_hole', 'source', 'source_differs', 'library', 'original_function', 'unsourced']
T0 = 0x100000                       # the PT_LOAD's start; HI is the end of its file bytes (.bss follows)
LIB_LO, CODE_HI = 0x34cfc0, 0x3b5630
CTORS = (0x451670, 0x451900)
# .data, .rodata, .sdata (the vtables sit between .ctors and .sdata, game objects all of them)
DATA_SECTIONS = [(DATA_LO, 0x41d000), (0x41d000, 0x44c100), (0x460e00, HI)]


def image_functions(t, rows, sinit_at):
    """a unit's functions and, at the address config/sinit_map.csv gives, its static initializer (section .init)"""
    fns = t.place_functions(rows)
    for n, shndx, value, size, bind in t.symlist:
        if n.startswith('__sinit_') and 0 < shndx < len(t.names) and t.names[shndx] == '.init' and t.name in sinit_at:
            t.func_addr[(shndx, value)] = (sinit_at[t.name], size, n)
            fns.append((shndx, value, size, n, sinit_at[t.name], size))
    return fns


def named_objects(t):
    """(address, symbol, its bytes, not relocated) of the data objects with an address comment (those data_audit reads)"""
    p = 'src/curated/%s.cpp' % t.name
    text = open(p, errors='replace').read() if os.path.exists(p) else ''
    defs = [(m.group(1), int(m.group(2), 16)) for rx in (DA['DEF'], DA['DEF2']) for m in rx.finditer(text)
            if not m.group(0).lstrip().startswith('extern')]
    defs += list(t.local.items())          # gp-relative, attribute and function-pointer comments too
    done = set()
    for name, a in defs:
        s = t.syms.get(name)
        if not s or (name, a) in done or not (T0 <= a < HI) or not s[2] or t.names[s[0]].startswith(DA['SKIP']):
            continue
        done.add((name, a))
        sec = t.secs[s[0]]
        yield a, s, bytearray(t.f[sec[4] + s[1]: sec[4] + s[1] + s[2]])


def sinit_addresses():
    return {r[0]: int(r[1], 16) for r in csv.reader(l for l in open('config/sinit_map.csv')
                                                    if not l.startswith(('#', 'tu')))}


def image(obj_dir, out_elf, strict=False, capture=None):
    """the whole executable from the objects: every curated function linked at its address (its original bytes
    when it cannot be: a different size or an unresolved symbol, or with strict=True one whose bytes differ),
    the static initializers and .ctors, the TUs' data (named objects, literals, jump tables), the VU1 microcode
    from src/vu; the libraries (>= 0x34cfc0) as the original's bytes, like an SDK's prebuilt archives; whatever
    is left (data the sources do not define yet) from the original, counted as unsourced"""
    rows = [r for r in csv.reader(open('config/curated_baseline.csv')) if r and r[0] != 'tu']
    resolve = symbol_map(rows)
    orig = bytes(build.extract_elf_bytes(ELF, T0, HI - T0))
    data = orig[LO - T0:]
    img = bytearray(HI - T0)
    prov = bytearray(HI - T0)
    clash = [0]

    def put(a, b, kind=None):
        o = a - T0
        if o < 0 or o + len(b) > len(img):
            return
        if any(prov[o:o + len(b)]):
            clash[0] += 1
        img[o:o + len(b)] = b
        if kind is not None:
            prov[o:o + len(b)] = bytes([kind]) * len(b)
            return
        same = orig[o:o + len(b)]
        if same == b:
            prov[o:o + len(b)] = bytes([P_SRC]) * len(b)
        else:
            prov[o:o + len(b)] = bytes(P_SRC if b[k] == same[k] else P_SRC_DIFF for k in range(len(b)))

    by_tu = collections.defaultdict(list)
    for r in rows:
        by_tu[r[0]].append(r)
    tus = sorted(by_tu)
    # the data-only TUs, compiled with the baseline's flags when their object is not there yet
    if os.path.exists('config/data_only_tus.txt'):
        import subprocess
        cb = {'__file__': os.path.abspath('tools/curated_baseline.py'), '__name__': 'cb'}
        exec(compile(open('tools/curated_baseline.py').read().split("\nhdr = re.compile")[0], 'cb', 'exec'), cb)
        for tu in open('config/data_only_tus.txt').read().split():
            obj = os.path.join(obj_dir, tu + '.o')
            if os.path.exists('src/curated/%s.cpp' % tu) and not os.path.exists(obj):
                subprocess.run([build.WIBO, cb['MWCC']] + cb['FLAGS'] + ['src/curated/%s.cpp' % tu, '-o', obj],
                               capture_output=True)
            tus.append(tu)
    sinit_at = sinit_addresses()
    st = collections.Counter()
    fallback = []
    for tu in tus:
        obj = os.path.join(obj_dir, tu + '.o')
        if not os.path.exists(obj):
            continue
        t = TU(tu, obj, resolve, data, 0)
        fns = image_functions(t, by_tu.get(tu, []), sinit_at)
        t.place_data()
        # functions
        for shndx, value, size, name, addr, osize in fns:
            s, linked, det, extra = link_one(t, shndx, value, size, addr, osize)
            st[('function', s)] += 1
            if s in ('size_diff', 'unresolved') or (s == 'differs' and strict):
                put(addr, bytes(build.extract_elf_bytes(ELF, addr, osize)), P_ORIG_FN)
                fallback.append([tu, name, '0x%06x' % addr, osize, s, det])
            else:
                put(addr, linked)
                if capture is not None:
                    capture.code(addr, linked)
        # named data objects (the address comments data_audit reads), their words relocated
        for a, s, b in named_objects(t):
            unknown = []
            for off, typ, sx in t.rel[s[0]]:
                o = off - s[1]
                if typ != 2 or not (0 <= o <= len(b) - 4):
                    continue
                tg = t.sym_addr(sx, struct.unpack_from('<I', b, o)[0])
                if tg is None:
                    unknown.append(o)
                else:
                    # a repeated literal (an RTTI name): the copy the original's word points at, if identical
                    tg = t.by_reference(sx, tg, struct.unpack_from('<I', orig, a + o - T0)[0])
                    struct.pack_into('<I', b, o, tg)
            put(a, bytes(b))
            for o in unknown:
                put(a + o, orig[a + o - T0:a + o - T0 + 4], P_ORIG_FN)
            st[('object', 'unknown_targets' if unknown else 'linked')] += 1
        # literals and jump tables where place_data put them
        for i, a in t.sec_addr.items():
            sec = t.secs[i]
            b = bytearray(t.f[sec[4]:sec[4] + sec[5]])
            for off, typ, sx in t.rel[i]:
                if typ == 2:
                    tg = t.sym_addr(sx, struct.unpack_from('<I', b, off)[0])
                    if tg is not None:
                        struct.pack_into('<I', b, off, tg)
            put(a, bytes(b))
            st[('literal_or_table', 'placed')] += 1
        # .ctors: the pointer to our static initializer, in the original's table
        slot = None
        if tu in sinit_at:
            w = struct.pack('<I', sinit_at[tu])
            k = orig.find(w, CTORS[0] - T0, CTORS[1] - T0)
            if k >= 0 and k % 4 == 0:
                slot = T0 + k
                put(slot, w)
                st[('ctors', 'placed')] += 1
        if capture is not None:
            capture.unit(t, slot)
    # the VU1 microcode
    import vu1asm
    for fn in sorted(os.listdir(vu1asm.VU_DIR)):
        if fn.endswith('.vsm'):
            a, b, _ = vu1asm.assemble(os.path.join(vu1asm.VU_DIR, fn))
            put(a, b)
            st[('vu_program', 'assembled')] += 1
    # the libraries' code, as prebuilt archives
    for o in range(LIB_LO - T0, CODE_HI - T0):
        if not prov[o]:
            img[o] = orig[o]
            prov[o] = P_LIB
    # the libraries' data: the linker lays each section out object by object, the game's TUs before the
    # archives, so in .data, .rodata and .sdata what follows the last byte our objects put there is theirs
    lib_data = []
    for lo, hi in DATA_SECTIONS:
        last = max((o for o in range(lo - T0, hi - T0) if prov[o] in (P_SRC, P_SRC_DIFF)), default=None)
        if last is not None:
            lib_data.append((T0 + last + 1, hi))
    print('library data after the game objects:', ' '.join('%06x-%06x' % r for r in lib_data))
    for lo, hi in lib_data:
        for o in range(lo - T0, hi - T0):
            if not prov[o]:
                img[o] = orig[o]
                prov[o] = P_LIB if orig[o] else P_NONE
    # the rest: zero bytes are padding / holes; nonzero ones are data the sources do not define yet
    gaps = []
    o = 0
    while o < len(img):
        if prov[o]:
            o += 1
            continue
        s = o
        while o < len(img) and not prov[o]:
            img[o] = orig[o]
            prov[o] = P_GAP if orig[o] else P_NONE
            o += 1
        nz = sum(1 for k in range(s, o) if orig[k])
        if nz:
            gaps.append(['0x%06x' % (T0 + s), o - s, nz])
    if capture is not None and not fallback and img == orig:
        capture.save(img, prov)
    # the ELF: the original's headers (one PT_LOAD at 0x100000) around the new segment bytes
    elf = bytearray(open(build.ELF_PATH, 'rb').read())
    phoff, = struct.unpack_from('<I', elf, 0x1c)
    phnum, = struct.unpack_from('<H', elf, 0x2c)
    for k in range(phnum):
        p_type, p_offset, p_vaddr = struct.unpack_from('<3I', elf, phoff + 32 * k)
        p_filesz, = struct.unpack_from('<I', elf, phoff + 32 * k + 16)
        if p_type == 1 and p_vaddr <= T0 < p_vaddr + p_filesz:
            fo = p_offset + T0 - p_vaddr
            elf[fo:fo + len(img)] = img
    os.makedirs(os.path.dirname(out_elf) or '.', exist_ok=True)
    open(out_elf, 'wb').write(elf)
    with open('config/relink_image.csv', 'w', newline='') as fh:
        w = csv.writer(fh, lineterminator='\n')
        w.writerow(['kind', 'tu_or_address', 'name_or_size', 'address_or_nonzero', 'size', 'status', 'detail'])
        for r in fallback:
            w.writerow(['function_from_original'] + r)
        for g in gaps:
            w.writerow(['unsourced_run', g[0], g[1], g[2], '', '', ''])
    cnt = collections.Counter(prov)
    regions = [('code', T0, LIB_LO), ('library code', LIB_LO, CODE_HI), ('VU1 microcode', 0x3b5680, DATA_LO),
               ('data/rodata', DATA_LO, 0x44c100), ('.init', 0x44c100, CTORS[0]), ('ctors', CTORS[0], CTORS[1]),
               ('vtables+sdata', CTORS[1], HI)]
    print('items:', dict(st), 'overlapping writes:', clash[0])
    for nm, lo, hi in regions:
        c = collections.Counter(prov[lo - T0:hi - T0])
        print('%-14s %8d B: ' % (nm, hi - lo) + ', '.join('%s %d' % (P_NAMES[k], c[k]) for k in sorted(c)))
    print('whole image %d B: ' % len(img) + ', '.join('%s %d (%.2f%%)' % (P_NAMES[k], cnt[k], 100.0 * cnt[k] / len(img))
                                                     for k in sorted(cnt)))
    print('image identical to the original:', bytes(img) == orig, '; differing bytes:',
          sum(1 for k in range(len(img)) if img[k] != orig[k]))
    print('wrote', out_elf)


if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else 'check'
    od = sys.argv[2] if len(sys.argv) > 2 else 'build/obj'
    if mode == 'image':
        capture = None
        if '--save-map' in sys.argv:
            import link_map
            capture = link_map.LinkMap()
        image(od, sys.argv[3] if len(sys.argv) > 3 and not sys.argv[3].startswith('--') else 'build/relinked/SCUS_972.11',
              strict='--strict' in sys.argv, capture=capture)
    else:
        check(od)
