#!/usr/bin/env python3
"""Compile the libraries (sdk/), relocate them and put each function and variable at its address.

    python3 tools/sdk_link.py [FILE ...]     compare with your copy of the game: all, or some files of sdk/
    python3 tools/sdk_link.py why ADDRESS    the words which differ, with the symbols our object uses there

sdk/files.csv says which file gives each function, and its compiler and flags. A function's address is in the comment
before it, a variable's in the one behind its declaration. What only the original can tell (where the strings and
constants without a name stand) is kept in config/sdk_map.json: addresses, and a short digest of each piece."""
import collections
import concurrent.futures
import csv
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import objcache  # noqa: E402

LIST, MAP, RESULT = 'sdk/files.csv', 'config/sdk_map.json', 'config/sdk_baseline.csv'
BASE, LIMIT, BSS_END = 0x100000, 0x460f80, 0x528000
KEY_USER = 'data/rt.c'                                     # it includes the RSA key: docs/rsa_key.md
CODE = (0x34cfc0, 0x3b5630)
RECIPE = 'own folder'                                      # part of the cache's key: change it with compile_unit()
WEAK = 13                                                  # Metrowerks' binding for what several files may define
# the linker's own word before the table of exceptions, which is empty: the start of the program
START_WORD = 0x460ef0, struct.pack('<I', BASE)
VERSIONS = {'2.9': '2.9-991111', 'mwcc': 'mwcc-3.0.3-020716'}
HEADERS = 'include/gcc'                                    # the compiler's own, relative to sdk/

Unit = collections.namedtuple('Unit', 'key file cc flags want public')     # want: address -> name
Sym = collections.namedtuple('Sym', 'name value size type bind sec')
Built = collections.namedtuple('Built', 'functions pieces inferred')
Item = collections.namedtuple('Item', 'address size bytes name problem')   # bytes: None when it cannot be linked


def u32(b, k):
    return struct.unpack_from('<I', b, k)[0]


def s16(v):
    return ((v & 0xffff) ^ 0x8000) - 0x8000


def digest(b):
    return hashlib.sha256(b).hexdigest()[:16]


def digest_at(address, b):
    """digest() of a piece of data without the RSA key, which may be another one (docs/rsa_key.md)"""
    import rsa_key
    lo, hi = max(rsa_key.ADDRESS - address, 0), min(rsa_key.ADDRESS + rsa_key.SIZE - address, len(b))
    return digest(b[:lo] + bytes(hi - lo) + b[hi:] if lo < hi else b)


def text_of(path):
    return objcache.read(path).decode('utf-8', 'replace')


# ---- the list of files ----------------------------------------------------------------------------------------------
def units():
    groups = collections.OrderedDict()
    for r in csv.DictReader(open(LIST)):
        g = groups.setdefault((r['file'], r['compiler'], r['flags'], r['kind'] == 'public source'), {})
        g[int(r['address'], 16)] = r['name']
    files = collections.Counter(k[0] for k in groups)
    for name in sorted(os.listdir('sdk/data')):            # variables only: no function names them
        if name.endswith('.c') and 'data/' + name not in files:
            m = re.match(r'// cc: (\S+)(.*)', text_of('sdk/data/' + name))
            groups['data/' + name, m[1], m[2].strip(), False] = {}
    out = []
    for (file, cc, flags, public), want in groups.items():
        flags = flags.split()
        key = file if files[file] < 2 else file + ' ' + ' '.join(f for f in flags if f.startswith('-D'))
        out.append(Unit(key, file, cc, flags, want, public))
    return out


# ---- compiling ------------------------------------------------------------------------------------------------------
def compiler_files(cc):
    """the programs which a compiler of files.csv needs"""
    cc, _, assembler = cc.partition('+')
    cc = VERSIONS.get(cc, cc)
    if cc.startswith('mwcc-'):
        return ['compiler/mwcps2-%s/mwccps2.exe' % cc[5:]]
    top = 'compiler/ee-gcc%s/' % cc
    version = {'2.96': '2.96-ee-001003-1'}.get(cc, cc.replace('2.9-', '2.9-ee-'))
    return [top + 'bin/ee-gcc', top + 'lib/gcc-lib/ee/%s/cc1' % version,
            'compiler/ee-gcc%s/ee/bin/as' % (assembler or cc)]


def run(cmd, **more):
    r = subprocess.run(cmd, capture_output=True, encoding='latin-1', timeout=300, **more)
    return r.returncode == 0, r.stdout + r.stderr


def compile_unit(u):
    """-> the object without its suffix, or None and what the compiler said. FILE.s is kept for asm_use()"""
    import build
    import curated_baseline as cb
    path, programs = 'sdk/' + u.file, compiler_files(u.cc)
    metrowerks = u.cc.startswith('mwcc')
    dirs = [] if u.public or metrowerks else [os.path.dirname(u.file)] + [HEADERS] * ('-I' + HEADERS not in u.flags)
    flags = u.flags + (cb.FLAGS if metrowerks else ['-nostdinc'])
    search = ['sdk/' + f[2:] for f in u.flags if f.startswith('-I') and f != '-I-'] + ['sdk/' + d for d in dirs]
    out = objcache.key(path, search, RECIPE, u.cc, flags, [objcache.file_hash(p) for p in programs])
    if os.path.exists(out + '.o'):
        return out, ''
    tmp = os.path.abspath('%s.%d' % (out, os.getpid()))
    if metrowerks:
        good, said = run([build.WIBO, programs[0]] + cb.FLAGS + u.flags + [path, '-o', tmp + '.o'])
    else:
        gcc = os.path.abspath(programs[0])
        # in the file's own folder and by its bare name: what cc1 leaves in its memory, and with it some of its code,
        # depends on the length of the names it is given
        folder, name = os.path.split(u.file)
        flags = [re.sub('^-I(?=.*\\w)', '-I' + os.path.relpath('.', folder) + '/', f) for f in u.flags + ['-I' + d for d in dirs[1:]]]
        # assembly (FILE.S) goes through the preprocessor and then the same way
        good, said = run([gcc, '-E' if name.endswith('.S') else '-S', '-nostdinc'] + [f for f in flags if f != '-nostdinc'] + (['-I.'] if dirs else []) + [name, '-o', tmp + '.s'], cwd='sdk/' + folder)
        if good:
            if '+' in u.cc:                                # one compiler with the assembler of another
                with open(tmp + '.s', encoding='latin-1', newline='') as f:
                    asm = f.read()
                # that assembler kept the empty slot after a comparison of floats
                asm = re.sub(r'(\n\tc\.\w+\.s\t[^\n]*\n\t)#nop', r'\1nop', asm)
                with open(tmp + '.s', 'w', encoding='latin-1', newline='') as f:
                    f.write(asm)
                cmd = [programs[2], '-G0', '-O2', '-mabi=eabi', '-o', tmp + '.o', tmp + '.s']
            else:
                cmd = [gcc, '-c'] + [f for f in u.flags if f[:2] in ('-O', '-G', '-g')] + [tmp + '.s', '-o', tmp + '.o']
            good, more = run(cmd)
            said += more
            os.replace(tmp + '.s', out + '.s')
    if not good or not os.path.exists(tmp + '.o'):
        if os.path.exists(tmp + '.o'):
            os.remove(tmp + '.o')
        return None, said or 'no object'
    os.replace(tmp + '.o', out + '.o')
    return out, said


def compile_all(todo):
    """-> {unit key: object}; stops with the compilers' messages when one fails"""
    missing = sorted({p for u in todo for p in compiler_files(u.cc) if not os.path.exists(p)})
    if missing:
        sys.exit('missing: %s\nrun tools/get_compilers.sh and make check-setup' % ' '.join(missing))
    if any(u.file == KEY_USER for u in todo):
        import rsa_key
        rsa_key.prepare(os.environ.get('KEY'))
    res = objcache.each(compile_unit, todo)
    bad = ['=== sdk/%s\n%s' % (u.key, said) for u, (o, said) in zip(todo, res) if not o]
    if bad:
        sys.exit('\n'.join(bad))
    return {u.key: o for u, (o, _) in zip(todo, res)}


# ---- names ----------------------------------------------------------------------------------------------------------
def marks_of(text):
    """function -> address, from the comment before each function"""
    d = {}
    for m in re.finditer(r'/\*\s*(0x[0-9a-fA-F]{6,8})\s*\(\d+ B\)(.*?)\*/(.*?)[{;]', text, re.S):
        head = re.sub(r'/\*.*?\*/|__attribute__\s*\(\(.*?\)\)|asm\s*\(".*?"\)', '', m[3], flags=re.S)
        n = re.findall(r'([\w$]+)\s*\(', head)
        if n:
            d[n[0]] = int(m[1], 16)
    return d


def externs_of(text):
    """variable -> address, from the comment behind a declaration, or behind a definition over several lines"""
    d = {}
    text = re.sub(r'__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)', '', text)
    for m in re.finditer(r'^(?!typedef|#)[^\n=;(]*?(?:\(\*+)?\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*(?:\)\s*\([^)]*\)\s*)?'
                         r'=.*?;[ \t]*/\*\s*(0x[0-9a-fA-F]{6,8})\b(?!\s*\()', text, re.S | re.M):
        d[m[1]] = int(m[2], 16)
    for line in text.splitlines():
        m = re.search(r'([\w$]+)\s*(?:\[[^\]]*\]\s*)*(?:\([^;]*\))?\s*(?:=[^;]*)?;\s*/\*\s*(0x[0-9a-fA-F]{6,8})\b(?!\s*\()',
                      line)
        if m:
            d[m[1]] = int(m[2], 16)
    return d


def game_names():
    d = {}
    for r in csv.reader(open('config/functions.csv')):
        if len(r) > 1 and re.fullmatch(r'\s*0x[0-9a-fA-F]+', r[1]):
            d[int(r[1], 16)] = r[0].strip()
    return {n: a for a, n in d.items() if not n.startswith('FUN_')}


def names_outside(all_units):
    """names which a file may use without saying where they stand: what most of the other files say"""
    votes = collections.defaultdict(collections.Counter)
    d = {}
    for file in sorted({u.file for u in all_units if not u.public}):
        text = text_of('sdk/' + file)
        if '/* image: 0x' in text:
            continue
        for n, a in externs_of(text).items():
            votes[n][a] += 1
        for n, a in marks_of(text).items():
            votes[n][a] += 5
    for n, c in votes.items():
        d[n] = c.most_common(1)[0][0]
    for n, a in game_names().items():
        d.setdefault(n, a)
    for u in all_units:
        if u.public:
            for a, n in u.want.items():
                d.setdefault(n, a)
    return d


class Names:
    def __init__(self, u, other):
        self.other, self.image = other, None
        if u.public:
            self.marks = {n: a for a, n in u.want.items()}
            self.own = dict(self.marks)
            return
        path = 'sdk/' + u.file
        dirs = ['sdk/' + f[2:] for f in u.flags if f.startswith('-I') and f != '-I-'] + ['sdk/' + HEADERS]
        full = '\n'.join(text_of(p) for p in objcache.closure(path, dirs) if p != path) + '\n' + text_of(path)
        self.marks = marks_of(text_of(path))
        # a program of the kernel runs at one address and stands at another, in an array
        m = re.search(r'/\* image: (0x\w+) at (0x\w+), \w+, (\d+) bytes', full)
        if m:
            self.image = int(m[1], 16), int(m[2], 16), int(m[3])
        # newlib writes the bits of its constants in the same kind of comment
        self.own = {n: a for n, a in externs_of(full).items() if m or BASE <= a < BSS_END}
        self.own.update(self.marks)

    def place(self, a):
        """where the bytes for address a stand in the executable"""
        if self.image and self.image[0] <= a < self.image[0] + self.image[2]:
            return a - self.image[0] + self.image[1]
        return a

    def find(self, table, n):
        a = table.get(n)
        return table.get(n.split('__F')[0]) if a is None and '__F' in n else a

    def mark(self, n):
        return self.find(self.marks, n)

    def code(self, n):
        a = self.mark(n)
        return self.other.get(n) if a is None else a

    def local(self, n):
        return self.find(self.own, n)

    def get(self, n):
        a = self.local(n)
        a = self.find(self.other, n) if a is None else a
        return int(n[4:], 16) if a is None and re.fullmatch(r'FUN_00[0-9a-f]{6}', n) else a


# ---- objects --------------------------------------------------------------------------------------------------------
class Obj:
    def __init__(self, path):
        f = open(path, 'rb').read()
        n, sx = struct.unpack_from('<HH', f, 48)
        S = self.S = [struct.unpack_from('<10I', f, u32(f, 32) + 40 * i) for i in range(n)]

        def name(table, o):
            o += S[table][4]
            return f[o:f.index(b'\0', o)].decode('latin-1')
        self.names = [name(sx, x[0]) for x in S]
        self.sym, self.rel, self.pair = [], collections.defaultdict(list), {}
        for x in S:
            if x[1] == 2:
                for k in range(x[4], x[4] + x[5], 16):
                    nm, v, size, info, _, sec = struct.unpack_from('<IIIBBH', f, k)
                    self.sym.append(Sym(name(x[6], nm), v, size, info & 15, info >> 4, sec))
            elif x[1] == 9:
                for k in range(x[4], x[4] + x[5], 8):
                    off, info = struct.unpack_from('<II', f, k)
                    self.rel[x[7]].append((off, info & 255, info >> 8))
        self.data = [f[x[4]:x[4] + x[5]] if x[1] != 8 else b'' for x in S]
        for i, rels in self.rel.items():
            self.pair_up(i, rels)
        self.fn = sorted((y for y in self.sym if y.type == 2 and 0 < y.sec < n), key=lambda y: (y.sec, y.value))
        self.fsize = {}
        for y, nx in zip(self.fn, self.fn[1:] + [None]):
            self.fsize[y] = y.size or (nx.value if nx and nx.sec == y.sec else S[y.sec][5]) - y.value

    def pair_up(self, i, rels):
        """each %hi with the %lo which follows it for the same symbol"""
        wait = collections.defaultdict(list)
        for off, t, j in rels:
            if t == 5:
                wait[j].append(off)
            elif t == 6:
                for h in wait.pop(j, ()):
                    self.pair[i, h] = off
        for off, t, j in rels:                             # a %hi listed after its %lo: the next one in the code
            if t == 5 and (i, off) not in self.pair:
                lo = [o for o, t2, k in rels if t2 == 6 and k == j and o > off]
                if lo:
                    self.pair[i, off] = min(lo)

    def alloc(self):
        """the sections with initialized data"""
        return [i for i, x in enumerate(self.S) if x[1] == 1 and x[2] & 2 and not x[2] & 4 and x[5]
                and not re.match(r'\.(reginfo|eh_frame|gcc|mwcats|comment|note)', self.names[i])]

    def hi_of(self, sec, off, j):
        """the %hi of a %lo: the last one before it in the code for the same symbol"""
        return max((o for o, t, k in self.rel[sec] if t == 5 and k == j and o < off), default=None)

    def parts(self, sec, lo, hi):
        """the relocations of a stretch: (offset, type, symbol, addend)"""
        out, d = [], self.data[sec]
        back = {self.pair.get((sec, off)): off for off, t, _ in self.rel[sec] if t == 5}
        for off, t, j in self.rel[sec]:
            if not lo <= off < hi:
                continue
            w = u32(d, off)
            if t == 2:
                add = w
            elif t == 4:
                add = (w & 0x3ffffff) << 2
            elif t == 5:
                p = self.pair.get((sec, off))
                add = ((w & 0xffff) << 16) + (s16(u32(d, p)) if p is not None else 0)
            elif t == 6:
                h = self.hi_of(sec, off, j)
                h = back.get(off) if h is None else h
                add = (((u32(d, h) & 0xffff) << 16) if h is not None else 0) + s16(w)
            else:
                add = s16(w)
            add &= 0xffffffff
            out.append((off, t, j, add - (1 << 32) if add >> 31 else add))
        return out


class Unlinked(Exception):
    pass


def target(o, names, pieces, j, add):
    """the address which a relocation means"""
    y = o.sym[j]
    if y.type != 3:
        a = names.get(y.name) if y.bind or names.local(y.name) is not None else None
        if a is not None:
            return a + add
        if not 0 < y.sec < len(o.S):
            raise Unlinked('no address: ' + y.name)
        add += y.value
    if o.S[y.sec][2] & 4:                                  # code of this file
        for q in reversed([q for q in o.fn if q.sec == y.sec]):
            if q.value <= add:
                a = names.code(q.name)
                if a is None:
                    raise Unlinked('no address: ' + q.name)
                return a + add - q.value
        raise Unlinked('code before the first function')
    here = pieces.get(y.sec, ())
    for off, z, a in here:
        if off <= add < off + z or add == off + z == o.S[y.sec][5]:
            return a + add - off
    if len(here) == 1 and here[0][1] == o.S[y.sec][5]:
        return here[0][2] + add - here[0][0]
    raise Unlinked('section %s+0x%x has no place' % (o.names[y.sec], add))


def linked(o, names, pieces, sec, lo, hi):
    """the bytes of a stretch of a section, relocated"""
    b = bytearray(o.data[sec][lo:hi])
    for off, t, j, add in o.parts(sec, lo, hi):
        a, k = target(o, names, pieces, j, add) & 0xffffffff, off - lo
        w = u32(b, k)
        if t == 2:
            w = a
        elif t == 4:
            w = w & 0xfc000000 | a >> 2 & 0x3ffffff
        elif t == 5:
            w = w & 0xffff0000 | (a + 0x8000 & 0xffffffff) >> 16
        elif t == 6:
            w = w & 0xffff0000 | a & 0xffff
        else:
            raise Unlinked('relocation type %d' % t)
        struct.pack_into('<I', b, k, w)
    return bytes(b)


def link_unit(job):
    """a unit's functions and pieces of data, linked; no byte of the original is needed"""
    u, path, pieces, other = job
    o, nm, functions, data = Obj(path + '.o'), Names(u, other), [], []

    def item(address, sec, lo, size, name):
        try:
            return Item(nm.place(address), size, linked(o, nm, pieces, sec, lo, lo + size), name, '')
        except Unlinked as e:
            return Item(nm.place(address), size, None, name, str(e))
    for y in o.fn:
        a = nm.mark(y.name)
        if a is not None and u.want.get(nm.place(a), '').split('__F')[0] == y.name.split('__F')[0]:
            functions.append(item(a, y.sec, y.value, o.fsize[y], y.name))
    for i in o.alloc():
        for off, z, a in pieces.get(i, ()):
            if z and BASE <= nm.place(a) < LIMIT:
                n = next((y.name for y in o.sym if y.type == 1 and y.sec == i and y.value == off and y.name), o.names[i])
                data.append(item(a, i, off, z, n))
    return functions, data


# ---- finding the places with the original ---------------------------------------------------------------------------
def first_copies(all_units):
    """a virtual table which several files of the C++ runtime make: the linker kept the copy of the first one"""
    runtime = [u for u in all_units if u.cc.startswith('mwcc')]
    paths, order, d = compile_all(runtime), [], {}
    for u in runtime:
        o, nm = Obj(paths[u.key] + '.o'), Names(u, {})
        own = [nm.mark(y.name) for y in o.fn if y.bind != WEAK and nm.mark(y.name) is not None]
        order.append((min(own, default=LIMIT), u.key, o))
    for _, key, o in sorted(order, key=lambda x: x[:2]):   # in the order of the functions which only one file has
        for y in o.sym:
            if y.bind == WEAK and y.type == 1:
                d.setdefault(y.name, key)
    return d


def places_of(job):
    """where the original has this unit's sections, and the names which only the original's code tells"""
    u, path, other, img, first = job
    o, nm = Obj(path + '.o'), Names(u, other)
    votes, inferred = collections.defaultdict(collections.Counter), collections.defaultdict(collections.Counter)
    pieces, tables = collections.defaultdict(list), u.file.startswith('data/')
    strings = []

    def word(a):
        a = nm.place(a)
        return u32(img, a - BASE) if BASE <= a < LIMIT - 3 else 0

    def look(places):
        for sec, v, z, a in places:
            for off, t, j, add in o.parts(sec, v, v + z):
                y, w = o.sym[j], word(a + off - v)
                if t == 2:
                    to = w
                elif t == 4:
                    to = (w & 0x3ffffff) << 2
                elif t == 6:
                    h = o.hi_of(sec, off, j)
                    if h is None or not v <= h < v + z:
                        continue
                    top = word(a + h - v)
                    if w >> 26 != u32(o.data[sec], off) >> 26 or top >> 26 != 15:
                        continue
                    to = ((top & 0xffff) << 16) + s16(w)
                else:
                    continue
                if y.type != 3 and (nm.get(y.name) if y.bind or nm.local(y.name) is not None else None) is not None:
                    continue
                if 0 < y.sec < len(o.S):
                    q = add + (0 if y.type == 3 else y.value)
                    if not o.S[y.sec][2] & 4 and not any(p <= q < p + n for p, n, _ in pieces[y.sec]):
                        votes[y.sec][to - q] += 1
                        strings.append((y.sec, q, to))
                elif y.name:
                    inferred[y.name][to - add] += 1
    for y in o.sym:                                        # a variable stands where its comment says
        if 0 < y.sec < len(o.S) and y.type == 1 and not o.S[y.sec][2] & 4 and nm.local(y.name) is not None \
                and (y.bind != WEAK or first.get(y.name) == u.key):
            pieces[y.sec].append((y.value, y.size, nm.local(y.name)))
    look([(y.sec, y.value, o.fsize[y], nm.mark(y.name)) for y in o.fn if nm.mark(y.name) is not None]
         + [(i, off, z, a) for i in o.alloc() for off, z, a in pieces[i]])
    if tables:                                             # each string stands where the table points
        for sec, q, to in strings:
            e = o.data[sec].find(b'\0', q) + 1
            if e and BASE <= to < LIMIT and not any(p == q for p, _, _ in pieces[sec]):
                pieces[sec].append((q, e - q, to))
    elif u.cc.startswith('mwcc'):                          # its linker moves each constant by itself
        done = 0
        while done < len(strings):
            where = collections.defaultdict(collections.Counter)
            for sec, q, to in strings:
                for y in o.sym:
                    if y.type == 1 and y.sec == sec and y.value <= q < y.value + y.size:
                        where[sec, y.value, y.size][to - q + y.value] += 1
            done, found = len(strings), []
            for (sec, v, z), c in where.items():
                if BASE <= c.most_common(1)[0][0] < BSS_END and not any(p == v for p, _, _ in pieces[sec]):
                    pieces[sec].append((v, z, c.most_common(1)[0][0]))
                    found.append((sec, v, z, pieces[sec][-1][2]))
            look([p for p in found if p[0] in o.alloc()])
        whole = {sec for sec, _, _ in strings} - {k for k, v in pieces.items() if v}
        for sec in whole:
            at = votes[sec].most_common(1)[0][0]
            if BASE <= at < BSS_END:
                pieces[sec].append((0, o.S[sec][5], at))
    else:                                                  # the rest of a section stands together
        for _ in range(5):                                 # a table can lead to another section
            found = []
            for sec, c in list(votes.items()):
                if any(p[1] == o.S[sec][5] and not p[0] for p in pieces[sec]):
                    continue
                at = c.most_common(1)[0][0]
                if BASE <= at < BSS_END or nm.image and at >> 31:
                    pieces[sec].append((0, o.S[sec][5], at))
                    found.append((sec, 0, o.S[sec][5], at))
            look([p for p in found if p[0] in o.alloc()])
    return ({k: sorted(v) for k, v in pieces.items() if v}, {n: c.most_common(1)[0] for n, c in inferred.items()})


def pool(work, todo):
    with concurrent.futures.ProcessPoolExecutor(objcache.jobs()) as ex:
        return list(ex.map(work, todo, chunksize=4))


def survey(img, all_units, objects):
    """-> the sections' places and the inferred names"""
    inferred, other, first = {}, names_outside(all_units), first_copies(all_units)
    for _ in range(2):
        res = pool(places_of, [(u, objects[u.key], other, img, first) for u in all_units])
        votes = collections.defaultdict(collections.Counter)
        for _, names in res:
            for n, (a, k) in names.items():
                votes[n][a] += k
        new = {n: c.most_common(1)[0][0] for n, c in votes.items() if n not in other}
        if not new:
            break
        inferred.update(new)                               # what newlib calls: its source has no addresses
        other.update(new)
    return {u.key: r[0] for u, r in zip(all_units, res)}, inferred


# ---- what the rest of the build uses --------------------------------------------------------------------------------
def link_all(all_units, objects, places, inferred):
    other = names_outside(all_units)
    for n, a in inferred.items():
        other.setdefault(n, a)
    return pool(link_unit, [(u, objects[u.key], places.get(u.key, {}), other) for u in all_units])


def compare(img):
    """compile everything and compare it with the original; img: its bytes from BASE. Writes RESULT.
    -> the document for MAP, the identical pieces [(address, bytes)], the functions which are not identical"""
    all_units = units()
    objects = compile_all(all_units)                       # an object's name is the hash of all it was made from
    key = objcache.of_files(LIST, 'config/functions.csv', *('tools/%s.py' % t for t in ('sdk_link', 'progress', 'asm_share', 'objcache'))), \
        sorted(objects.items()), hashlib.sha256(img).hexdigest()
    doc, good, bad, rows = objcache.found('libraries', key) or objcache.keep(
        'libraries', key, compare_objects(img, all_units, objects))
    with open(RESULT, 'w', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(('address', 'size', 'function', 'file', 'form', 'status'))
        w.writerows(('0x%06x' % r[0],) + r[1:] for r in rows)
    return doc, good, bad


def compare_objects(img, all_units, objects):
    import progress
    places, inferred = survey(img, all_units, objects)
    good, bad, rows, checks, data = [START_WORD], [], [], {}, {}
    for u, (functions, pieces) in zip(all_units, link_all(all_units, objects, places, inferred)):
        forms = progress.sdk_forms(u, objects[u.key], functions)
        nm = Names(u, {})
        left = {nm.place(a): n for a, n in u.want.items()}
        for f in functions:
            left.pop(f.address, None)
            there = img[f.address - BASE:f.address - BASE + f.size]
            words = sum(f.bytes[k:k + 4] != there[k:k + 4] for k in range(0, f.size, 4)) if f.bytes else 0
            state = 'exact' if f.bytes == there else '%d words differ' % words if f.bytes else f.problem
            rows.append((f.address, f.size, f.name, u.file, forms[f.name], state))
            if f.bytes == there:
                good.append((f.address, f.bytes))
                checks['%x' % f.address] = digest(f.bytes)
            else:
                bad.append(rows[-1])
        for a, n in left.items():
            rows.append((a, 0, n, u.file, 'C', 'not in the object'))
            bad.append(rows[-1])
        for p in pieces:
            if p.bytes and p.bytes == img[p.address - BASE:p.address - BASE + p.size]:
                good.append((p.address, p.bytes))
                data['%x+%x' % (p.address, p.size)] = digest_at(p.address, p.bytes)
    doc = {'names': {n: a for n, a in sorted(inferred.items())}, 'units': {k: v for k, v in sorted(places.items()) if v},
           'functions': checks, 'data': data}
    return doc, good, sorted(bad), sorted(rows)


def save(doc):
    with open(MAP, 'w', newline='\n') as f:
        f.write('{\n')
        f.write(',\n'.join('"%s": {\n%s\n}' % (k, ',\n'.join('%s: %s' % (json.dumps(str(a)), json.dumps(v)) for a, v in sorted(
            d.items()))) for k, d in doc.items()))
        f.write('\n}\n')


def link():
    """every piece of the libraries which MAP lists, checked against its digest: [(address, bytes)]"""
    doc, all_units = json.load(open(MAP)), units()
    objects = compile_all(all_units)
    places = {k: {int(i): [tuple(p) for p in v] for i, v in d.items()} for k, d in doc['units'].items()}
    out, functions, data = [START_WORD], dict(doc['functions']), dict(doc['data'])
    for fns, pieces in link_all(all_units, objects, places, doc['names']):
        for f in fns:
            if f.bytes and functions.get('%x' % f.address) == digest(f.bytes):
                del functions['%x' % f.address]
                out.append((f.address, f.bytes))
        for p in pieces:
            k = '%x+%x' % (p.address, p.size)
            if p.bytes and doc['data'].get(k) == digest_at(p.address, p.bytes):
                data.pop(k, None)
                out.append((p.address, p.bytes))
    if functions or data:
        sys.exit('of the libraries, %d functions and %d pieces of data are not as %s says:\n%s'
                 % (len(functions), len(data), MAP, '\n'.join(sorted(functions)[:20] + sorted(data)[:20])))
    return out


# ---- commands -------------------------------------------------------------------------------------------------------
def original():
    import build
    return bytes(build.extract_elf_bytes(build.load_elf(), BASE, LIMIT - BASE))


def one_by_one(files):
    """compare some files: the rest of the libraries is not compiled"""
    img, doc = original(), json.load(open(MAP))
    all_units = units()
    names = {f[4:] if f.startswith('sdk/') else f for f in files}
    todo = [u for u in all_units if u.file in names]
    if names - {u.file for u in todo}:
        sys.exit('not in %s: %s' % (LIST, ' '.join(sorted(names - {u.file for u in todo}))))
    other = names_outside(all_units)
    for n, a in doc['names'].items():
        other.setdefault(n, a)
    objects, first = compile_all(todo), first_copies(all_units)
    n = differ = 0
    for u in todo:
        places, _ = places_of((u, objects[u.key], other, img, first))
        functions, nm = link_unit((u, objects[u.key], places, other))[0], Names(u, {})
        for a, name in sorted(u.want.items()):
            if nm.place(a) not in {f.address for f in functions}:
                n, differ = n + 1, differ + 1
                print('0x%06x %s: the object does not have it' % (nm.place(a), name))
        for f in functions:
            n += 1
            there = img[f.address - BASE:f.address - BASE + f.size]
            if f.bytes != there:
                differ += 1
                print('0x%06x %s: %s' % (f.address, f.name, '%d of %d words differ' % (sum(
                    f.bytes[k:k + 4] != there[k:k + 4] for k in range(0, f.size, 4)), f.size // 4) if f.bytes else f.problem))
    print('%d functions, %d differ; no byte copied from the original' % (n, differ))
    return differ


def why(address):
    img, doc, all_units, a = original(), json.load(open(MAP)), units(), int(address, 16)
    other = names_outside(all_units)
    other.update({n: x for n, x in doc['names'].items() if n not in other})
    for u in all_units:
        nm = Names(u, other)
        if a not in map(nm.place, u.want):
            continue
        path = compile_all([u])[u.key]
        places, _ = places_of((u, path, other, img, first_copies(all_units)))
        f = next((f for f in link_unit((u, path, places, other))[0] if f.address == a), None)
        if not f or not f.bytes:
            sys.exit('%s: %s' % (u.key, f.problem if f else 'the object does not have it'))
        o = Obj(path + '.o')
        y = next(y for y in o.fn if y.name == f.name)
        uses = {off - y.value: '%s + 0x%x' % (o.sym[j].name or o.names[o.sym[j].sec], add)
                for off, _, j, add in o.parts(y.sec, y.value, y.value + f.size)}
        print('%s, %s, %d bytes' % (f.name, u.key, f.size))
        for k in range(0, f.size, 4):
            ours, there = u32(f.bytes, k), u32(img, a - BASE + k)
            if ours != there:
                print('0x%06x +0x%-4x ours %08x  original %08x  %s' % (a + k, k, ours, there, uses.get(k, '')))
        return
    sys.exit('%s gives no function at 0x%x' % (LIST, a))


def main():
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    v = sys.argv[1:]
    if v[:1] == ['why'] and len(v) == 2:
        return why(v[1])
    if v and v[0].startswith('-'):
        sys.exit(__doc__)
    if v:
        return one_by_one(v)
    doc, _, bad = compare(original())
    save(doc)
    for a, size, name, file, _, state in bad:
        print('0x%06x %s (%s, %d bytes): %s' % (a, name, file, size, state))
    print('%d functions identical, %d not; %d pieces of data identical; no byte copied from the original' % (len(doc['functions']), len(bad), len(doc['data'])))


if __name__ == '__main__':
    sys.exit(bool(main()))
