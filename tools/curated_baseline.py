"""Baseline: how close the curated source already is to the shipped code.

Compiles every curated TU (src/curated/<TU>.cpp, the ones config/units.txt
registers) with the original compiler (MWCC: the repo's default flags plus
-Cpp_exceptions off; C++ mode by the .cpp extension; zlib's units with their own: tools/zlib_units.py) and compares each function that carries a
`/* 0x00ADDR (SIZE B` header against the ELF:

  exact      same size, every word equal once the relocated immediates are
             masked (registers count; no opcode pair is taken as equal: a lb
             for the original's lbu is a wrong type in the source). Only
             config/relink.csv (tools/relink.py) says that the relocations
             reach the right place too: linked_exact is the final word
  gate       not exact, but build.py's compare_function accepts it (it also
             allows swapped/permuted independent instructions, register
             renames and post-link fixes)
  same_size  same size, some words differ
  size_diff  different size
  missing    no compiled symbol for it (inlined, or a name mismatch)

`form` says how the function is written: the rule is category() in tools/asm_share.py.

`similarity` compares the instruction sequence by opcode class only
(registers and immediates ignored), 0..1, as a hint of how far off it is.

    python3 tools/curated_baseline.py [TU ...]
Writes config/curated_baseline.csv and prints a summary per TU.
"""
import bisect
import collections
import csv
import difflib
import glob
import hashlib
import os
import re
import struct
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import asm_share  # noqa: E402
import build  # noqa: E402
import objcache  # noqa: E402
import progress  # noqa: E402
import cxx_names  # noqa: E402
import zlib_units  # noqa: E402

OUT_DIR = os.environ.get('OUT_DIR', 'build/obj')
# The repo's default flags plus -Cpp_exceptions off: the original was built
# without C++ exceptions (353 more functions match, none fewer). include/mwcc
# holds headers only MWCC needs (a provisional stdarg.h). Small data up to 2
# bytes: the original reaches its 1- and 2-byte globals through $gp (404 of
# its 415 gp variables are bytes, 5 halfwords); 4 loses 404 functions.
# Intrinsics on (-O4's other half): the original inlines strcpy of a literal
# into an array of known alignment (lq/ld/lw/lh/lb), calls it through a
# pointer; with the C library declared extern "C" (as <string.h>).
# Inline depth 8: the original expands nested inline helpers (68 of the 76
# functions it changes come nearer the original's size; 4 gives the same,
# 2 and -inline deferred are worse).
FLAGS = ['-c', '-O3,p', '-opt', 'intrinsics', '-inline', 'level=8', '-nosyspath', '-gccinc', '-Cpp_exceptions', 'off',
         '-I' + os.path.join(build.INCLUDE_DIR, 'mwcc'), '-I' + build.INCLUDE_DIR,
         '-sdatathreshold=2', '-str', 'readonly'] + os.environ.get('XFLAGS', '').split()
MWCC = os.path.join(build.COMPILER_DIR, 'mwccps2.exe')

hdr = re.compile(r'^/\* 0x00([0-9a-f]{6}) \((\d+) B')
MADE = re.compile(r'^   0x00([0-9a-f]{6}) \((\d+) B\) (\w+)$')          # a thunk, in the list after a class
member = re.compile(r'^(?:[A-Za-z_][\w \*&]*[ \*&])?(\w+)::(~?)(\w+)\s*\(')
fdef = re.compile(r'^[A-Za-z_][\w \*&:<>,]*?\b(\w+)\s*\(')


def registered_tus():
    return open('config/units.txt').read().split()


def unit_source(tu):
    return zlib_units.source(tu) if zlib_units.is_unit(tu) else 'src/curated/%s.cpp' % tu


def unit_functions(tu):
    """[(name, addr, size)] of a unit: from its comments, for zlib from config/zlib.csv"""
    return zlib_units.functions(tu) if zlib_units.is_unit(tu) else curated_functions('src/curated/%s.cpp' % tu)


def curated_functions(path):
    """[(name, addr, size)] from the '/* 0x00ADDR (SIZE B' headers"""
    out = []
    pending = None
    for line in open(path, encoding='utf-8', errors='replace').read().replace('\r\n', '\n').split('\n'):
        m = hdr.match(line)
        if m:
            pending = (int(m.group(1), 16), int(m.group(2)))
            continue
        m = MADE.match(line)
        if m:
            out.append((m.group(3), int(m.group(1), 16), int(m.group(2))))
        m = member.match(line)
        if pending and m:
            out.append(('%s_%s' % (m.group(1), 'dtor' if m.group(2) else m.group(3)),) + pending)
            pending = None
        if pending and line and not line.startswith((' ', '\t', '/*', '#', '*', '{')):
            m = fdef.match(line)
            # 'struct X *Name(...)' returns a struct pointer: a definition, not a declaration
            if m and not line.startswith(('typedef', 'extern')) and not (
                    line.startswith('struct') and (';' in line or not line.rstrip().endswith(')'))):
                out.append((m.group(1), pending[0], pending[1]))
            pending = None
    return out


def compiler(tu):
    return (zlib_units.COMPILER, zlib_units.FLAGS) if zlib_units.is_unit(tu) else (MWCC, FLAGS)


def cached(tu):
    """where the cache has the object for the unit's source as it is now"""
    program, flags = compiler(tu)
    return objcache.key(unit_source(tu), [f[2:] for f in flags if f.startswith('-I')], flags,
                        objcache.file_hash(program)) + '.o'


def need_objects(tus, obj_dir):
    """stop unless every unit has its object, made from its source as it is now. Without this a comparison would
    be about nothing, or about an older source"""
    bad = []
    for tu in tus:
        obj, out = os.path.join(obj_dir, tu + '.o'), cached(tu)
        if not os.path.isfile(obj):
            bad.append(tu + ': no object')
        elif not os.path.isfile(out) or objcache.file_hash(out) != objcache.file_hash(obj):
            bad.append(tu + ': the object is not from the present source')
    if bad or not tus:
        sys.exit('%s: %d of %d objects are missing or old; run make\n%s' % (obj_dir, len(bad), len(tus), '\n'.join(bad[:20])))


def compile_unit(tu, obj_dir):
    """compile a unit, or take its object from the cache -> (whether it compiled, what the compiler said)"""
    source, obj, out = unit_source(tu), os.path.join(obj_dir, tu + '.o'), cached(tu)
    os.makedirs(objcache.CACHE, exist_ok=True)
    if os.path.exists(obj):
        os.remove(obj)
    said = ''
    if not os.path.exists(out):
        tmp = '%s.%d.o' % (out, os.getpid())
        program, flags = compiler(tu)
        r = subprocess.run([build.WIBO, program] + flags + [source, '-o', tmp], capture_output=True, encoding='utf-8',
                           errors='replace')
        said = re.sub(r"### mwcc\w+\.exe Usage Warning:\n#   Environment variable 'MWCIncludes' not found\n", '',
                      r.stdout + r.stderr).strip()
        if r.returncode != 0 or not os.path.isfile(tmp):
            return False, said or 'no object'
        os.replace(tmp, out)
    shutil.copyfile(out, obj)
    return True, said


def parse_obj(path):
    """{base name: (bytes, relocs)} for every FUNC symbol, local ones too"""
    data = open(path, 'rb').read()
    if data[:4] != b'\x7fELF':
        return {}
    shoff, = struct.unpack_from('<I', data, 32)
    shentsize, shnum, shstrndx = struct.unpack_from('<HHH', data, 46)

    def sh(i):
        return struct.unpack_from('<IIIIIIIIII', data, shoff + i * shentsize)
    secs = [sh(i) for i in range(shnum)]
    shstr = secs[shstrndx]

    def secname(i):
        o = shstr[4] + secs[i][0]
        return data[o:data.index(b'\0', o)].decode()
    text = {i: s for i, s in enumerate(secs) if secname(i) == '.text' or secname(i).startswith('.text.')}
    relocs = collections.defaultdict(dict)
    symtab = strtab = None
    for i, s in enumerate(secs):
        if s[1] == 9 and s[7] in text:
            for j in range(0, s[5], s[9] or 8):
                off, info = struct.unpack_from('<II', data, s[4] + j)
                relocs[s[7]][off] = info & 0xff
        if s[1] == 2:
            symtab = s
            strtab = secs[s[6]]
    out = {}
    if symtab is None:
        return out
    for j in range(0, symtab[5], symtab[9] or 16):
        st_name, st_value, st_size, st_info, _, st_shndx = struct.unpack_from('<IIIBBH', data, symtab[4] + j)
        if st_info & 0xf not in (2, 13) or st_shndx not in text:         # 13: MWCC's own, a thunk for one
            continue
        o = strtab[4] + st_name
        name = data[o:data.index(b'\0', o)].decode()
        s = text[st_shndx]
        size = st_size or s[5]
        body = data[s[4] + st_value:s[4] + st_value + size]
        rel = {off - st_value: t for off, t in relocs[st_shndx].items() if st_value <= off < st_value + size}
        base = cxx_names.plain(name)
        out.setdefault(base, (body, rel))
    return out


def opclass(w):
    op = w >> 26
    if op == 0:
        return (0, w & 0x3f)
    if op == 1:
        return (1, (w >> 16) & 0x1f)
    if op in (0x11, 0x12):
        return (op, (w >> 21) & 0x1f, w & 0x3f)
    return (op,)


def trim_pad(orig, body, addr):
    """orig without the link's alignment padding when body is shorter: the
    catalog size runs over the zero words to the next 16-byte boundary"""
    size = len(orig)
    if len(body) < size and addr + size <= (addr + len(body) + 15) & ~15 and not any(orig[len(body):]):
        return orig[:len(body)]
    return orig


def hash_of(value):
    return hashlib.sha256(repr(value).encode()).hexdigest()


STARTS = None


def next_start(addr):
    """the first known function start past addr (config/functions.csv and the
    curated catalog), or None"""
    global STARTS
    if STARTS is None:
        st = set()
        for l in open('config/functions.csv'):
            f = [x.strip() for x in l.split(',')]
            if len(f) > 2 and f[1].startswith('0x'):
                a = int(f[1], 16)
                # a catalog entry of one or two words off the 16-byte grid is a
                # function's tail Ghidra split off (a switch's shared `jr ra; nop`):
                # every function starts 16-aligned, so it ends the one before
                if a & 15 and f[2].isdigit() and int(f[2]) <= 8:
                    continue
                st.add(a)
        for tu in registered_tus():
            if os.path.exists(unit_source(tu)):
                st.update(a for n, a, z in unit_functions(tu))
        STARTS = sorted(st)
    i = bisect.bisect_right(STARTS, addr)
    return STARTS[i] if i < len(STARTS) else None


def fit_orig(elf, addr, size, body):
    """The original's bytes to compare body with. The words from addr + size
    up to the next function are this function's: the link's zero padding past
    a shorter body (every function starts 16-aligned: trim_pad), or a last
    delay slot the catalog size left out when body is longer and still ends
    before the next function (or the next 16-byte boundary, none known)."""
    orig = build.extract_elf_bytes(elf, addr, size)
    if len(body) > size:
        nxt = next_start(addr)
        limit = nxt if nxt is not None else (addr + size + 15) & ~15
        if addr + len(body) <= limit:
            return build.extract_elf_bytes(elf, addr, len(body))
    return trim_pad(orig, body, addr)


def words(b):
    return [struct.unpack_from('<I', b, i)[0] for i in range(0, len(b) - len(b) % 4, 4)]


def compare_unit(tu, obj, elf):
    """a row for each function of a unit"""
    funcs, forms, rows = unit_functions(tu), progress.unit_forms(tu), []
    objf, share = parse_obj(obj), {} if zlib_units.is_unit(tu) else asm_share.counts(tu, unit_source(tu), *compiler(tu))
    for name, addr, size in funcs:
        if name not in objf:
            rows.append([tu, name, '0x%06x' % addr, size, '', 'missing', '', '', forms.get(name, 'C')])
            continue
        body, rel = objf[name]
        size0 = size
        # the words up to the next 16-byte boundary: padding or a lost delay slot
        orig = fit_orig(elf, addr, size, body)
        size = len(orig)
        ow, cw = words(orig), words(body)
        oc, cc = [opclass(w) for w in ow], [opclass(w) for w in cw]
        sim = 1.0 if oc == cc else difflib.SequenceMatcher(None, oc, cc, autojunk=False).ratio()
        diff = ''
        if len(body) == size:
            bad = [i for i in range(len(ow)) if not build._words_match(ow[i], cw[i], 4 * i, rel)]
            diff = len(bad)
            if not bad:
                status = 'exact'
            elif build.compare_function(elf, name, addr, size, body, rel):
                status = 'gate'
            else:
                status = 'same_size'
        elif build.compare_function(elf, name, addr, size, body, rel):
            status = 'gate'
        else:
            status = 'size_diff'
        rows.append([tu, name, '0x%06x' % addr, size0, len(body), status, diff, '%.3f' % sim,
                     progress.measured(forms.get(name, 'C'), cw, share.get(name))])
    return rows


def main(tus=()):
    tus = list(tus) or registered_tus()
    os.makedirs(OUT_DIR, exist_ok=True)
    elf = build.load_elf()
    next_start(0)
    here = objcache.of_files('tools/curated_baseline.py', 'tools/build.py', 'tools/progress.py', 'tools/asm_share.py', 'tools/zlib_units.py',
                             'tools/cxx_names.py', 'config/zlib.csv', build.ELF_PATH,
                             *sorted(glob.glob('include/**/*.h', recursive=True))), hash_of(STARTS)
    done_before, now = objcache.found('compared', here) or {}, {}

    def compile_and_count(tu):
        result = compile_unit(tu, OUT_DIR)
        if result[0] and not zlib_units.is_unit(tu):
            asm_share.counts(tu, unit_source(tu), *compiler(tu))
        return result

    def compared(tu, obj):
        key = objcache.of_files(unit_source(tu), obj)
        now[tu] = key, done_before[tu][1] if done_before.get(tu, ('',))[0] == key else compare_unit(tu, obj, elf)
        return now[tu][1]
    rows = []
    errors = {}
    for tu, (good, out) in zip(tus, objcache.each(compile_and_count, tus)):
        obj = os.path.join(OUT_DIR, tu + '.o')
        if not good:
            errors[tu] = out
            forms = progress.unit_forms(tu)
            for name, addr, size in unit_functions(tu):
                rows.append([tu, name, '0x%06x' % addr, size, '', 'compile_error', '', '', forms.get(name, 'C')])
            continue
        rows += compared(tu, obj)
        done = collections.Counter(r[5] for r in rows if r[0] == tu)
        print('%-36s %4d fns  exact %4d  gate %3d  same_size %4d  size_diff %4d  missing %3d' %
              (tu, sum(done.values()), done['exact'], done['gate'], done['same_size'],
               done['size_diff'], done['missing']), flush=True)
    if any(done_before.get(tu) != x for tu, x in now.items()):
        objcache.keep('compared', here, dict(done_before, **now))
    with open(os.environ.get('OUT_CSV', 'config/curated_baseline.csv'), 'w', newline='') as fo:
        w = csv.writer(fo, lineterminator='\n')
        w.writerow(['tu', 'function', 'address', 'size', 'compiled_size', 'status', 'diff_words',
                    'similarity', 'form'])
        w.writerows(sorted(rows, key=lambda r: r[2]))
    with open(os.path.join(OUT_DIR, 'errors.txt'), 'w') as fo:
        for tu, e in errors.items():
            fo.write('=== %s\n%s\n' % (tu, e))
    tot = collections.Counter(r[5] for r in rows)
    n = len(rows)
    print('\nTUs %d (compile errors %d); functions %d' % (len(tus), len(errors), n))
    for k in ('exact', 'gate', 'same_size', 'size_diff', 'missing', 'compile_error'):
        print('  %-14s %5d  %5.1f%%' % (k, tot[k], 100.0 * tot[k] / max(n, 1)))
    sims = [float(r[7]) for r in rows if r[7] != '']
    if sims:
        print('  mean opcode similarity of compiled functions: %.3f' % (sum(sims) / len(sims)))
        print('  similarity >= 0.95 (not exact): %d' %
              sum(1 for r in rows if r[7] != '' and r[5] not in ('exact',) and float(r[7]) >= 0.95))
    if errors:
        print('compile errors in:', ' '.join(sorted(errors)))
    return rows, errors


if __name__ == '__main__':
    sys.exit(bool(main(sys.argv[1:])[1]))
