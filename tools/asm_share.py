#!/usr/bin/env python3
"""How many instructions of a function of the game come from the named hardware operations (include/curated/*_ops.h,
vu0.h, v4.h ...). The Metrowerks compiler gives no listing which says so. The unit is therefore compiled a second time, only to count: its
source with all macros expanded, and in front of each asm statement a mark which no other code has, `lb $zero, N($zero)`.
The marks found in a function say which statements it holds, through macros and inline functions too.

    python3 tools/asm_share.py [UNIT ...]     every function with operations: their instructions, all, VU0 registers named

category() is the rule of the figures, for the game and the libraries. For the libraries sdk/files.csv has its result."""
import json
import os
import re
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build  # noqa: E402
import objcache  # noqa: E402

CPP = 'compiler/ee-gcc2.96/bin/ee-gcc'
TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\b(?:__asm__|__asm|asm)\b\s*(?:__volatile__\b|volatile\b)?\s*([({])', re.S)
VF = re.compile(r'\$?\bvf(?!0?0\b)\d')                     # a register of VU0 by its number; $vf0 is a constant


def category(by_compiler, operations, total, syscall, named, bound, variables, vf, public=False):
    """how a function is written. operations: how many of its `total` instructions come from asm; named: its source names
    an operation; bound: how many of its own variables are bound to a register by number; vf: an operation names $vf1 to
    $vf31. A function whose registers the source fixes does not count as C when half of it or more is operations, or when half of its
    variables or more are bound"""
    if not by_compiler:
        return 'public assembly' if public else 'whole function asm'
    if syscall and total <= 4:
        return 'system call stub'
    if (bound or vf) and (2 * operations >= total or bound and 2 * bound >= variables):
        return 'instruction by instruction'
    return 'C with named operations' if operations or named or bound else 'C'


def instructions(text, native):
    """the instructions of a statement: (how many, whether one names a register of VU0)"""
    if not native:                                         # only the strings before the first colon
        out, depth = [], 0
        for m in re.finditer(r'"((?:\\.|[^"\\])*)"|[():]', text):
            if m[0][0] == '"':
                out.append(m[1])
            elif m[0] == ':' and not depth:
                break
            else:
                depth += {'(': 1, ')': -1}.get(m[0], 0)
        text = ''.join(out).replace('\\n', '\n').replace('\\t', ' ')
    lines = [re.sub(r'^\s*[\w$.@]+:\s*', '', x).strip() for x in re.split(r'[\n;]', text)]
    lines = [x for x in lines if x and x[0] != '#' and (x[0] != '.' or re.match(r'\.(word|long)\b', x))]
    return len(lines), any(VF.search(x) for x in lines)


def mark(text):
    """-> the source with a mark in each asm statement, [(instructions, vf)] of the statements 1, 2, ..."""
    out, last, found, end = [], 0, [], 0
    for m in TOKEN.finditer(text):
        if not m[1] or m.start() < end:
            continue
        depth, end = 1, m.end()
        for x in re.finditer(r'"(?:\\.|[^"\\])*"|[(){}]', text[m.end():]):
            depth += {'(': 1, '{': 1, ')': -1, '}': -1}.get(x[0], 0)
            if not depth:
                end = m.end() + x.start()
                break
        native = m[1] == '{'
        found.append(instructions(text[m.end():end], native))
        out += [text[last:m.end()], ' lb $zero, %d($zero); ' % len(found) if native else '"lb $0, %d($0)\\n" ' % len(found)]
        last = m.end()
    return ''.join(out) + text[last:], found


def counts(tu, source, program, flags):
    """function -> (instructions from operations, whether one names a VU0 register), kept beside the unit's object"""
    import curated_baseline as cb
    out = objcache.key(source, [f[2:] for f in flags if f.startswith('-I')], flags, objcache.file_hash(program),
                       objcache.file_hash('tools/asm_share.py')) + '.share'
    if os.path.exists(out):
        return json.load(open(out))
    r = subprocess.run([CPP, '-x', 'c', '-E', '-P', '-undef', '-nostdinc', '-D__MWERKS__=0x3030', '-D__cplusplus=1'] +
                       [f for f in flags if f.startswith('-I')] + [source], capture_output=True)
    if r.returncode:
        sys.exit('%s: %s' % (source, r.stderr.decode('latin-1')[-2000:]))
    text, found = mark(r.stdout.decode('latin-1'))
    if len(found) > 0x7fff:
        sys.exit('%s: too many asm statements to mark' % source)
    share = {}
    copy = '%s.%d.cpp' % (out, os.getpid())
    with open(copy, 'w', encoding='latin-1', newline='') as f:
        f.write(text)
    r = subprocess.run([build.WIBO, program] + flags + [copy, '-o', copy + '.o'], capture_output=True)
    if r.returncode or not os.path.isfile(copy + '.o'):
        sys.exit('%s, with marks: %s' % (source, (r.stdout + r.stderr).decode('latin-1')[-2000:]))
    for name, (body, _) in cb.parse_obj(copy + '.o').items():
        there = [found[(w & 0xffff) - 1] for w in cb.words(body) if w >> 16 == 0x8000 and 0 < w & 0xffff <= len(found)]
        if there:
            share[name] = sum(n for n, _ in there), any(vf for _, vf in there)
    os.remove(copy)
    os.remove(copy + '.o')
    with open(out + '.new', 'w') as f:
        json.dump(share, f)
    os.replace(out + '.new', out)
    return share


def main(tus):
    import curated_baseline as cb
    for tu in tus or cb.registered_tus():
        if not cb.zlib_units.is_unit(tu):
            size = {n: z // 4 for n, a, z in cb.unit_functions(tu)}
            for name, (n, vf) in counts(tu, cb.unit_source(tu), *cb.compiler(tu)).items():
                if name in size:
                    print('%-28s %-44s %4d of %4d %s' % (tu, name, n, size[name], 'vf' if vf else ''))


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main(sys.argv[1:])
