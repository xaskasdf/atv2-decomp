#!/usr/bin/env python3
"""sinit_baseline.py [OBJ_DIR]: compare each TU's static initializer (__sinit_<TU>, section .init) with the
original one config/sinit_map.csv assigns to it (config/static_initializers.csv gives the bounds); relocated
words are masked. Writes config/sinit_baseline.csv (sinit,size,tu,our_size,status,words_differing).
OBJ_DIR (default build/obj) must hold <TU>.o from a curated_baseline.py run."""
import csv, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import build

OBJ_DIR = sys.argv[1] if len(sys.argv) > 1 else 'build/obj'
ELF = build.load_elf()


def sinit_of(obj):
    f = open(obj, 'rb').read()
    shoff = struct.unpack_from('<I', f, 0x20)[0]
    shentsize, shnum, shstrndx = struct.unpack_from('<HHH', f, 0x2e)
    secs = [struct.unpack_from('<IIIIIIIIII', f, shoff + i * shentsize) for i in range(shnum)]

    def nm(off, tab):
        s = f[tab[4] + off:]
        return s[:s.index(b'\0')].decode()
    names = [nm(s[0], secs[shstrndx]) for s in secs]
    symtab = [s for s in secs if s[1] == 2][0]
    strtab = secs[symtab[6]]
    for j in range(0, symtab[5], 16):
        st_name, st_value, st_size, st_info, st_other, st_shndx = struct.unpack_from('<IIIBBH', f, symtab[4] + j)
        if nm(st_name, strtab).startswith('__sinit_') and st_shndx < len(names) and names[st_shndx] == '.init':
            sec = secs[st_shndx]
            body = f[sec[4] + st_value: sec[4] + st_value + st_size]
            relocs = set()
            for s in secs:
                if s[1] == 9 and s[7] == st_shndx:
                    for k in range(0, s[5], 8):
                        relocs.add(struct.unpack_from('<I', f, s[4] + k)[0] & ~3)
            return body, {r - st_value for r in relocs}
    return None, None


def main():
    bounds = {}
    for r in csv.reader(l for l in open('config/static_initializers.csv') if not l.startswith(('#', 'name'))):
        bounds[int(r[1], 16)] = int(r[3])
    owner = {int(r[1], 16): r[0] for r in csv.reader(l for l in open('config/sinit_map.csv') if not l.startswith(('#', 'tu')))}
    rows = []
    for addr in sorted(bounds):
        size = bounds[addr]
        tu = owner.get(addr, '')
        if not tu:
            rows.append(['0x%08x' % addr, size, '', '', 'unmapped', ''])
            continue
        obj = os.path.join(OBJ_DIR, tu + '.o')
        body, relocs = sinit_of(obj) if os.path.exists(obj) else (None, None)
        if body is None:
            rows.append(['0x%08x' % addr, size, tu, '', 'missing', ''])
            continue
        orig = bytes(build.extract_elf_bytes(ELF, addr, len(body)))
        bad = 0
        for k in range(0, len(body), 4):
            a = struct.unpack_from('<I', body, k)[0]
            b = struct.unpack_from('<I', orig, k)[0]
            if a != b and not (k in relocs and a >> 26 == b >> 26 and (a >> 26 in (2, 3) or (a >> 16) & 0x3ff == (b >> 16) & 0x3ff)):
                bad += 1
        # the original's window can end in alignment padding (nop words)
        real = size
        full = bytes(build.extract_elf_bytes(ELF, addr, size))
        while real > len(body) and full[real - 4:real] == bytes(4):
            real -= 4
        status = 'exact' if not bad and len(body) == real else ('same_size' if len(body) == real else 'size_diff')
        rows.append(['0x%08x' % addr, size, tu, len(body), status, bad])
    with open('config/sinit_baseline.csv', 'w', newline='') as fh:
        w = csv.writer(fh, lineterminator='\n')
        w.writerow(['sinit', 'size', 'tu', 'our_size', 'status', 'words_differing'])
        w.writerows(rows)
    import collections
    print(dict(collections.Counter(r[4] for r in rows)))


if __name__ == '__main__':
    main()
