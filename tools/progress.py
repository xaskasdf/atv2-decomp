#!/usr/bin/env python3
"""How much of the game and of the libraries is identical, and how much of it is C.

    python3 tools/progress.py            print both tables
    python3 tools/progress.py --write    put them into README.md
    python3 tools/progress.py --check    fail when README.md says something else

The numbers come from the tables which `make` writes: config/curated_baseline.csv, relink.csv and sdk_baseline.csv."""
import collections
import csv
import functools
import glob
import os
import re
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import asm_share  # noqa: E402
import cxx_names  # noqa: E402
import objcache  # noqa: E402
import zlib_units  # noqa: E402

FORMS = collections.OrderedDict((                          # the rule: category() in tools/asm_share.py
    ('C', 'C or C++'),
    ('public source', 'C, public source without changes (zlib, newlib, libgcc)'),
    ('C with named operations', 'C or C++ with named hardware operations'),
    ('instruction by instruction', 'instruction by instruction: not counted as C'),
    ('system call stub', 'system call stub'),
    ('whole function asm', 'whole function in assembly'),
    ('public assembly', 'assembly, public source (newlib), 8 of 12 with small changes')))
START, END = '<!-- figures: tools/progress.py --write -->\n', '<!-- end of figures -->'
ASM = re.compile(r'\b(?:asm|__asm__|__asm)\b\s*(?:volatile\b|__volatile__\b)?\s*[({]')


# ---- libraries: what the compiler's output says ---------------------------------------------------------------------
def asm_use(listing, names):
    """function -> [the compiler wrote its body, instructions from asm, one of them is syscall, one names a register of VU0],
    from FILE.s"""
    d, cur, app = {}, None, False
    for raw in listing.splitlines():
        line = raw.strip()
        if line.startswith(('#APP', '#NO_APP')):
            app = line.startswith('#APP')
            continue
        for x in line.split(';') if app else [line]:
            x = x.split('#')[0].strip()
            m = re.match(r'\.ent\s+([\w$]+)', x)
            if not m and app:
                m = re.match(r'([\w$]+):', x)
                m = m if m and m[1] in names and m[1] != cur else None
            if m:
                cur = m[1]
                d.setdefault(cur, [not app, 0, False, False])
            elif re.match(r'\.end\b', x):
                cur = None
            elif app and cur and x:
                x = re.sub(r'^[\w$.]+:\s*', '', x)
                d[cur][3] |= bool(asm_share.VF.search(x))
                if re.match(r'\.(word|long)\b', x):
                    d[cur][1] += len(x.split(','))
                elif x and x[0] != '.':
                    d[cur][1] += 1
                    d[cur][2] |= x.split()[0] == 'syscall'
    return d


@functools.lru_cache(None)
def categories():
    """address -> form, for the libraries: the column `category` of sdk/files.csv"""
    return {int(r['address'], 16): 'public source' if r['kind'] == 'public source' and r['category'] == 'C' else r['category']
            for r in csv.DictReader(open('sdk/files.csv'))}


def sdk_forms(u, path, functions):
    """name -> form, for the linked functions of a unit of tools/sdk_link.py. What the compiler wrote must agree with it"""
    text = objcache.read('sdk/' + u.file).decode('utf-8', 'replace')
    out = {f.name: categories()[f.address] for f in functions}
    marks = list(re.finditer(r'/\*\s*(0x[0-9a-fA-F]{6,8})\s*\(\d+ B', text))
    binds = {int(m[1], 16) for m, nx in zip(marks, marks[1:] + [None])
             if re.search(r'\bregister\b[^;{}]*\b(REG|__asm__)\s*\(', strip_comments(text[m.start():nx.start() if nx else len(text)]))}
    if u.cc.startswith('mwcc'):
        forms = source_forms(text, {})
        use = {f.name: (forms.get(cxx_names.plain(f.name), forms.get(f.name, 'C')) != 'whole function asm', 0, False, False) for f in functions}
    else:
        use = asm_use(open(path + '.s', encoding='latin-1').read(), {f.name for f in functions})
        if u.file.endswith('.S'):
            use = {f.name: (False, f.size // 4, False, False) for f in functions}
    for f in functions:
        by_compiler, n, syscall, vf = use.get(f.name, (True, 0, False, False))
        form, total = out[f.name], f.size // 4
        if (form not in FORMS or by_compiler == (form in ('whole function asm', 'public assembly')) or (n or f.address in binds) and form in ('C', 'public source')
                or (form == 'system call stub') != (by_compiler and syscall and total <= 4)
                or 2 * n >= total and form == 'C with named operations' and vf):
            sys.exit('sdk/files.csv: %s (%s) is not `%s`: %d of its %d instructions come from asm%s'
                     % (f.name, u.file, form, n, total, ', and it binds registers' if f.address in binds else ''))
    return out


# ---- Metrowerks: it gives no listing, so the source is read ---------------------------------------------------------
def strip_comments(text):
    return re.sub(r'/\*.*?\*/|//[^\n]*', ' ', text, flags=re.S)


def helpers(text):
    """the macros and inline functions of a text: name -> body"""
    text, d = strip_comments(text), collections.defaultdict(str)
    for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)((?:[^\n\\]|\\.|\\\n)*)', text, re.M):
        d[m[1]] += m[2]
    for m in re.finditer(r'\binline\b[^;{}()]*?(\w+)\s*\(', text):
        brace, end = text.find('{', m.end()), text.find(';', m.end())
        if 0 <= brace and (end < 0 or brace < end):
            depth = 0
            for k in range(brace, len(text)):
                depth += {'{': 1, '}': -1}.get(text[k], 0)
                if not depth:
                    d[m[1]] += text[brace:k + 1]
                    break
    return d


def with_asm(bodies):
    """the helpers which hold assembly, also through another helper"""
    words = {n: set(re.findall(r'\w+', b)) for n, b in bodies.items()}
    bad = {n for n, b in bodies.items() if ASM.search(b)}
    while True:
        more = {n for n, w in words.items() if n not in bad and w & bad}
        if not more:
            return bad
        bad |= more


def source_forms(text, shared):
    """function -> form, from the comments with address and size before each function"""
    bodies = dict(shared)
    for n, b in helpers(text).items():
        bodies[n] = bodies.get(n, '') + b
    bad, out = with_asm(bodies), {}
    marks = list(re.finditer(r'^/\*\s*0x[0-9a-fA-F]{6,8}\s*\(\d+ B', text, re.M))
    for m, nx in zip(marks, marks[1:] + [None]):
        span = strip_comments(text[m.start():nx.start() if nx else len(text)])
        head = re.search(r'^[A-Za-z_][^;{}]*?\b(\w+)\s*\([^;{}]*\)[^;{}]*\{', span, re.M)
        if not head:
            continue
        end = re.search(r'^\}', span[head.end() - 1:], re.M)
        body = span[head.end() - 1:head.end() - 1 + end.end()] if end else span[head.end() - 1:]
        if re.search(r'\basm\b', head[0]):
            out[head[1]] = 'whole function asm'
        else:
            out[head[1]] = 'C with named operations' if ASM.search(body) or set(re.findall(r'\w+', body)) & bad else 'C'
    return out


@functools.lru_cache(None)
def shared_helpers():
    d = collections.defaultdict(str)
    for p in sorted(glob.glob('include/**/*.h', recursive=True)):
        for n, b in helpers(objcache.read(p).decode('utf-8', 'replace')).items():
            d[n] += b
    return d


def unit_forms(tu):
    """function -> form as the source reads, for a unit of the game"""
    if zlib_units.is_unit(tu):                             # C without a line of assembly
        return {n: 'public source' for n, a, z in zlib_units.functions(tu)}
    text = objcache.read('src/curated/%s.cpp' % tu).decode('utf-8', 'replace').replace('\r\n', '\n')
    return source_forms(text, shared_helpers())


def measured(form, words, share):
    """the form of a function of the game, from how its source reads and from what tools/asm_share.py counted in it. The compiler never
    uses VU0 by itself: its instructions come from operations, also inside a vector class"""
    if form in ('public source', 'whole function asm'):
        return form
    n, vf = share or (0, False)
    named = form != 'C' or any(w >> 26 in (0x12, 0x36, 0x3e) for w in words)
    return asm_share.category(True, n, len(words), False, named, 0, 0, vf)


# ---- figures --------------------------------------------------------------------------------------------------------
def game():
    linked = {r['address']: r['linked'] for r in csv.DictReader(open('config/relink.csv'))}
    for r in csv.DictReader(open('config/curated_baseline.csv')):
        yield r['form'], int(r['size']), r['status'] == 'exact' and linked.get(r['address']) == 'linked_exact'


def derived():
    """the functions which the two compilers of tools/derive_compiler.py give, beside what released builds give: those numbers
    were counted once, its comment has them for every build"""
    files = {r['file'] for r in csv.DictReader(open('sdk/files.csv')) if r['compiler'] == 'mwcc-3.0.3-loop8'}
    zlib = [r['status'] == 'exact' for r in csv.DictReader(open('config/curated_baseline.csv')) if zlib_units.is_unit(r['tu'])]
    runtime = [r['status'] == 'exact' for r in csv.DictReader(open('config/sdk_baseline.csv')) if r['file'] in files]
    return ('**Derived compilers**\n\n'
            'No released build is known which gives all of these functions, so they are compiled with changed copies of released\n'
            'ones (`tools/derive_compiler.py`). They are in the tables above too. That builds like these existed is an inference.\n\n'
            '| Functions | Compiler | Identical | With one released build | With the better of two |\n| --- | --- | ---: | ---: | ---: |\n'
            '| zlib 1.0, unmodified source, in the game | 2.3 (991202) and three rules | %d of %d | 28 (2.3-991202) | 33 (and 2.3.3-000906) |\n'
            '| C++ runtime, in the libraries | 3.0.3 (020716) with one limit changed | %d of %d | 40 (3.0.1-020123) | 42 (and 3.0.3-020716) |\n'
            % (sum(zlib), len(zlib), sum(runtime), len(runtime)))


def own_flags():
    """the files whose flags were chosen because they keep the original's instructions, not because the original had them"""
    d = {}
    for r in csv.DictReader(open('sdk/files.csv')):
        x = [f for f in r['flags'].split() if re.match('-ftrapv|-fno-delayed-branch|-fcall-used-', f)]
        if x:
            d[r['file']] = x
    return ('**Flags chosen by us**\n\nThese flags keep the original\'s instructions as they are. It is not known that the original was built with them.\n\n'
            + '\n'.join('- `sdk/%s`: %s' % (f, ', '.join('`%s`' % y for y in x)) for f, x in sorted(d.items())) + '\n')


def libraries():
    for r in csv.DictReader(open('config/sdk_baseline.csv')):
        yield r['form'], int(r['size']), r['status'] == 'exact'


def table(rows):
    n, size, good, good_size = (collections.Counter() for _ in range(4))
    for form, z, same in rows:
        for k in (form, 'all'):
            n[k] += 1
            size[k] += z
            good[k] += same
            good_size[k] += z * same
    out = ['| Written as | Functions | Identical | Bytes | Identical |', '| --- | ---: | ---: | ---: | ---: |']
    for k, title in list(FORMS.items()) + [('all', '**all**')]:
        if n[k]:
            out.append('| %s | %d | %d | %s | %s |' % (title, n[k], good[k], format(size[k], ','), format(good_size[k], ',')))
    return '\n'.join(out)


def figures():
    note = derived() + '\n' + own_flags()
    return '**Game and engine**\n\n%s\n\n**Libraries**\n\n%s\n\n%s' % (table(game()), table(libraries()), note)


def main(args):
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    text, new = open('README.md', encoding='utf-8').read(), figures()
    a, b = text.index(START) + len(START), text.index(END)
    if '--check' in args:
        if text[a:b] != new:
            sys.exit('README.md has other figures than config/: run python3 tools/progress.py --write')
    elif '--write' in args:
        with open('README.md', 'w', encoding='utf-8', newline='\n') as f:
            f.write(text[:a] + new + text[b:])
    else:
        print(new)


if __name__ == '__main__':
    main(sys.argv[1:])
