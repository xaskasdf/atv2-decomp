#!/usr/bin/env python3
"""Build the executable without the original one, for the automatic check on GitHub.

    python3 tools/link_map.py OUT_ELF

relink.py finds where each literal and guard goes by looking at the original. `make` records what it found in
config/link_map.json: addresses and a short digest per function, none of the original's bytes. With that map, this
program compiles the game and the libraries (tools/sdk_link.py, with config/sdk_map.json), links them and writes the
whole ELF. Every byte comes from source. With KEY=generated or KEY=FILE in the environment the RSA
key is another one (docs/rsa_key.md). After a change that moves a unit's sections, run
`make` again to renew the map."""
import collections
import csv
import hashlib
import json
import os
import struct
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

MAP = 'config/link_map.json'
ELF_SHA = '11b80faea827c5550df607d24c8c4f38a9e44cf55e3ecac9e1daeb3aca9d7c49'
BASE, LIMIT, BSS_END = 0x100000, 0x460f80, 0x525900
LIBRARY, VU, DATA, INIT = 0x34cfc0, 0x3b5630, 0x4044a0, 0x44c100
CTORS, VTABLES = 0x451670, 0x451900


def sha(b):
    return hashlib.sha256(b).hexdigest()


def digest(b):
    return sha(b)[:16]


def data_area(start, size):
    end = start + size
    return DATA <= start < end <= INIT or VTABLES <= start < end <= LIMIT


class LinkMap:
    """what relink.image() found, recorded only when the image is identical and nothing in it was substituted"""

    def __init__(self):
        self.units, self.checks = {}, {}

    def code(self, addr, b):
        self.checks['%x' % addr] = digest(b)

    def unit(self, t, slot):
        self.units[t.name] = {'ctor': slot, 'sections': sorted(t.sec_addr.items()), 'guards': dict(t.guard_at)}

    def save(self, img, prov):
        import relink
        if any(k in (relink.P_LIB, relink.P_GAP) for k in prov):
            sys.exit('some bytes have no source: see config/relink_image.csv')
        doc = {'units': self.units, 'checks': self.checks}
        with open(MAP, 'w', newline='\n') as f:
            f.write('{\n')
            for i, k in enumerate(('units', 'checks')):
                f.write('"%s": {\n%s\n}%s\n' % (k, ',\n'.join('"%s": %s' % (a, json.dumps(v, sort_keys=True))
                                                              for a, v in sorted(doc[k].items())), ',' if not i else ''))
            f.write('}\n')
        print('wrote ' + MAP)


class Segment:
    def __init__(self):
        self.data = bytearray(LIMIT - BASE)
        self.used = bytearray(LIMIT - BASE)

    def put(self, addr, b):
        o, e = addr - BASE, addr - BASE + len(b)
        if o < 0 or e > len(self.data):
            sys.exit('0x%x is outside the image' % addr)
        if any(self.used[o:e]):
            if any(u and x != y for u, x, y in zip(self.used[o:e], self.data[o:e], b)):
                sys.exit('two objects disagree at 0x%x' % addr)
        self.data[o:e] = b
        self.used[o:e] = b'\1' * len(b)


def make_elf(segment, compiler, gp):
    """the ELF32 around the segment, as the original linker wrote it: two PT_LOAD (the second one empty), stripped
    symbol tables, the compiler's identification from crt0.o"""
    align = lambda v, a: (v + a - 1) & -a
    names, index = bytearray(1), {}
    for n in ('shstrtab', 'debug', 'line', 'strtab', 'symtab', 'comment', 'reginfo'):
        index[n] = len(names)
        names += b'.' + n.encode() + b'\0'
    comment = compiler + b'PlayStation2\0'
    registers = struct.pack('<6I', 0xffffffff ^ (1 << 27) ^ 1, 0, 0xffffffff, 0, 0, gp)     # all but r0 and k1
    load = 0x80
    strings = load + len(segment)
    text = align(strings + len(names), 16)
    info = align(text + len(comment), 4)
    shoff = info + len(registers)
    table = [(0,) * 10,
             (index['shstrtab'], 3, 0, 0, strings, len(names), 0, 0, 1, 1),
             (index['strtab'], 3, 0, 0, 0, 0, 0, 0, 1, 1),
             (index['symtab'], 2, 0, 0, 0, 0, 2, 0, 1, 16),
             (0, 1, 7, BASE, load, len(segment), 0, 0, 128, 1),
             (0, 1, 3, BSS_END, strings, 0, 0, 0, 16, 1),
             (index['comment'], 1, 0, 0, text, len(comment), 0, 0, 1, 1),
             (index['reginfo'], 0x70000006, 0, 0, info, len(registers), 0, 0, 4, 1)]
    out = bytearray(shoff + 40 * len(table))
    struct.pack_into('<16sHH5I6H', out, 0, b'\x7fELF\x01\x01\x01', 2, 8, 1, BASE + 8, 52, shoff, 0x20924000,
                     52, 32, 2, 40, len(table), 1)
    struct.pack_into('<8I', out, 52, 1, load, BASE, BASE, len(segment), BSS_END - BASE, 7, 128)
    struct.pack_into('<8I', out, 84, 1, strings, BSS_END, BSS_END, 0, 0, 6, 16)
    for start, b in ((load, segment), (strings, names), (text, comment), (info, registers)):
        out[start:start + len(b)] = b
    for i, entry in enumerate(table):
        struct.pack_into('<10I', out, shoff + 40 * i, *entry)
    return bytes(out)


def compiler_name(obj):
    """crt0.o's .comment"""
    import relink
    f, secs, names = relink.DA['parse'](obj)[:3]
    sec = secs[names.index('.comment')]
    return f[sec[4]:sec[4] + sec[5]]


def compile_units(units, obj_dir):
    import curated_baseline as cb
    import objcache
    os.makedirs(obj_dir, exist_ok=True)
    errors = [(tu, said) for tu, (good, said) in
              zip(units, objcache.each(lambda tu: cb.compile_unit(tu, obj_dir), units)) if not good]
    if errors:
        sys.exit('\n'.join('=== %s\n%s' % e for e in errors))


def relocate(t, index, start, b):
    for off, typ, sx in t.rel.get(index, []):
        o = off - start
        if 0 <= o < len(b):
            target = t.sym_addr(sx, struct.unpack_from('<I', b, o)[0]) if typ == 2 else None
            if target is None:
                sys.exit('%s: data relocation to %s not resolved' % (t.name, t.symlist[sx][0]))
            struct.pack_into('<I', b, o, target)
    return b


def link(obj_dir, plan):
    import relink as r
    import sdk_link
    import vu1asm
    rows = [x for x in csv.reader(open('config/curated_baseline.csv')) if x and x[0] != 'tu']
    by_unit = collections.defaultdict(list)
    for x in rows:
        by_unit[x[0]].append(x)
    pending = {int(x[2], 16) for x in rows}
    sinit_at = r.sinit_addresses()
    resolve = r.symbol_map(rows)
    seg, bad, slots = Segment(), [], set()
    for tu, unit in sorted(plan['units'].items()):
        t = r.TU(tu, os.path.join(obj_dir, tu + '.o'), resolve, b'', 0)
        fns = r.image_functions(t, by_unit[tu], sinit_at)
        t.guard_at = unit['guards']
        t.sec_addr = {i: a for i, a in unit['sections']}
        if any(not LIMIT <= a < BSS_END for a in t.guard_at.values()) or \
                any(not 0 < i < len(t.secs) or not data_area(a, t.secs[i][5]) for i, a in t.sec_addr.items()):
            sys.exit('%s: its sections changed; run make to renew %s' % (tu, MAP))
        for index, value, size, name, addr, limit in fns:
            b, missing = t.link_function(index, value, size, addr)
            if size > limit and not any(b[limit:]):
                b = b[:limit]
            lo, hi = (INIT, CTORS) if t.names[index] == '.init' else (BASE, LIBRARY)
            if missing or not lo <= addr < addr + len(b) <= hi or digest(b) != plan['checks'].get('%x' % addr):
                bad.append('%s %s 0x%x%s' % (tu, name, addr, ': unresolved ' + ' '.join(missing[:3]) if missing else ''))
                continue
            seg.put(addr, b)
            pending.discard(addr)
        for a, s, b in r.named_objects(t):
            seg.put(a, relocate(t, s[0], s[1], b))
        for i, a in t.sec_addr.items():
            sec = t.secs[i]
            seg.put(a, relocate(t, i, 0, bytearray(t.f[sec[4]:sec[4] + sec[5]])))
        if unit['ctor'] is not None:
            slots.add(unit['ctor'])
            seg.put(unit['ctor'], struct.pack('<I', sinit_at[tu]))
    if bad or pending:
        sys.exit('%d functions differ from the original, %d not built:\n%s'
                 % (len(bad), len(pending), '\n'.join(bad[:40] or ['0x%x' % a for a in sorted(pending)[:40]]))
                 + '\nIf make says they are identical, commit the %s it wrote.' % MAP)
    if slots != set(range(CTORS, VTABLES, 4)):
        sys.exit('.ctors is not complete')
    programs = 0
    for fn in sorted(os.listdir(vu1asm.VU_DIR)):
        if fn.endswith('.vsm'):
            a, b, _ = vu1asm.assemble(os.path.join(vu1asm.VU_DIR, fn))
            seg.put(a, b)
            programs += 1
    library = sdk_link.link()
    for a, b in library:
        seg.put(a, b)
    print('%d functions, %d initializers, %d VU1 programs, %d pieces of the libraries'
          % (len(rows), len(slots), programs, len(library)))
    return make_elf(seg.data, compiler_name(os.path.join(obj_dir, 'crt0.o')), r.GP)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = os.path.abspath(sys.argv[1])
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    plan = json.load(open(MAP))
    obj_dir = 'build/map_obj'
    compile_units(sorted(plan['units']), obj_dir)
    elf = link(obj_dir, plan)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'wb').write(elf)
    key = os.environ.get('KEY')
    if key:
        import rsa_key
        print('SHA-256 %s, built with KEY=%s, so NOT the original, by design' % (sha(elf), key))
        if not os.path.exists(rsa_key.ORIGINAL):
            sys.exit('not compared: %s is needed for that' % rsa_key.ORIGINAL)
        elf = rsa_key.replaced(elf, rsa_key.load(rsa_key.ORIGINAL), rsa_key.BASE - rsa_key.OFFSET)
        print('with the original\'s key in its place:')
    print('SHA-256', sha(elf), 'identical to the original' if sha(elf) == ELF_SHA else 'DIFFERENT from the original')
    sys.exit(sha(elf) != ELF_SHA)


if __name__ == '__main__':
    main()
