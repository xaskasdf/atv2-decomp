#!/usr/bin/env python3
"""Checks that need neither the compilers nor the game: run on every pull request. With the game in config/ it also
looks for arrays which are the original's code."""
import ast
import base64
import csv
import hashlib
import itertools
import json
import os
import re
import struct
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
ME = 'tools/check_repo.py'
BINARY = re.compile(r'(?i)\.(exe|dll|o|a|so|elf|bin|iso|img|irx|tar|t?gz|bz2|t?xz|zip|7z|zst|s|pyc)$|SCUS_972')
PATHS = re.compile(rb'/home/\w|/mnt/[a-z]/Users|[A-Za-z]:[\\/]+Users[\\/]|/usr/local/sce')
# names of tools which are not part of the project, as digests
NAMES = {'29447fab346b1477', '3ea125d0bff386e6', '487b91042c7cf27a', '57de4cf40144bdf7', '5d72436256ada538',
         '60965168ce762e94', '7813670ff886c2f9', '7d3194f79e645c42', '897939b397a816da', '94a168d2da574b00',
         'c70eca6b0f88f44d', 'c857d09db23e6822', 'd298391b07433318'}
NOTES = re.compile(rb'(?i)\blanguage model\b|\bAI[- ](agent|tool|assist|model|generated)|\bagents? S?\d+\b|\bS\d{1,2}/\w')


class TOOLS:
    @staticmethod
    def search(data):
        for word in re.finditer(rb'(?i)[a-z]+(?:-[a-z]+)*', data):
            for part in {word[0].lower(), *word[0].lower().split(b'-')}:
                if hashlib.sha256(part).hexdigest()[:16] in NAMES:
                    return word
        return NOTES.search(data)


CODE_WORDS = re.compile(r'(?:\.(?:word|long)\s+0x[0-9a-fA-F]{7,8}\b[^\n]*\n\s*"?\s*){6}|\bincbin\b')
BLOB = re.compile(r'[A-Za-z0-9+/]{160}')
COMPILERS = {'2.96', '2.9+2.96', '2.9-991111-01+2.96', 'mwcc', 'mwcc-3.0.3-loop8'}
GAME = 'config/SCUS_972.11'
# newlib's own assembly for this processor: source, not a compiler's output
PUBLIC_ASM = re.compile(r'sdk/newlib/string/(mem|str)[a-z]+\.S')
# files with functions which are assembly as a whole; each says why
WHOLE = {'src/curated/crt0.cpp', 'sdk/runtime/throw_asm.cpp', 'sdk/libkernl/sifdc.c', 'sdk/libkernl/tlb_handlers.c', 'sdk/libkernl/kernel_alarm2.c',}
ASM = re.compile(r'\b(asm|__asm__|__asm)\b')
BINDS = re.compile(r'#\s*define\s+\w+\(\w+\)\s+__asm__\s*\(\s*"\$"\s*#\w+\s*\)\s*(\\?\s*)$')         # REG(n): a variable lives in register n
INSTRUCTION = re.compile(r'"\s*(\w+:\s*)?[a-z][a-z0-9.]*[ \t]+(%[a-z]?\d+\s*[,("]|\$(\d+|vf\d+\w?|vi\d+|f\d+|[a-z][a-z0-9]|zero|ACC|Q)\b\s*[,("\\])|"\s*\.(set|word|long|align|globl|ent)\b')
# the RSA key of the executable must not be here: SHA-256 (its start) of each 16 bytes of its two numbers, in both orders
KEY = set(('0e3db5cf5a1fa53a 1034f1e131dddf51 10b09a6bbc165737 1164f5c53491135b 22c184df7d1503e8 3766ef8a7c353f1a '
             '3a09f6068bf3d805 56a9dc0b94312834 86ca2307535acc96 8fca8b0394ecf2c1 a1fc5f5d29ebe363 a253bb31e51a5e95 '
             'df1610ae5450eb93 e1fa70b9ca1f7b92 f0dfcb10ec42ad15 f2c0dc5828fdc68d').split())


def arrays(text):
    """the numbers of each array with at least 8 of them"""
    text = re.sub(r'/\*.*?\*/|//[^\n]*', '', text, flags=re.S)
    for m in re.finditer(r'\[[^\]]*\]\s*=\s*\{([^;]*?)\}\s*;', text):
        v = [int(x, 0) for x in re.findall(r'(?<![\w.])(?:0[xX][0-9a-fA-F]+|[1-9]\d*|0)(?![\w.])', m[1])]
        if len(v) >= 8:
            yield text.count('\n', 0, m.start()) + 1, v


def is_code(v, code):
    """a stretch of 32 bytes of the array stands in the original's code"""
    for size, form in ((4, '<I'), (2, '<H'), (1, '<B')):
        if max(v) >> 8 * size or max(v) >> 8 * size - 8 == 0 and size > 1:
            continue
        b = b''.join(struct.pack(form, x) for x in v)
        for k in range(0, len(b) - 31, 32):
            if len(set(b[k:k + 32])) > 8 and code.find(b[k:k + 32]) >= 0:
                return True
    return False


def hidden_bytes(text):
    """the bytes which a text may spell: runs of numbers as bytes, halfwords or words, escapes, hexadecimal, base64"""
    for t in {text, re.sub(r'/\*.*?\*/|//[^\n]*', '', text, flags=re.S)}:
        v = [int(x, 0) for x in re.findall(r'(?<![\w.])(?:0[xX][0-9a-fA-F]+|[1-9]\d*|0)(?=[uUlL]*(?![\w.]))', t)]
        for size, form in ((1, 'B'), (2, 'H'), (4, 'I'), (8, 'Q')):
            for fits, run in itertools.groupby(v, lambda x: x >> 8 * size == 0):
                run = list(run) if fits else []
                if len(run) * size >= 16:
                    for order in '<>'[:1 if size == 1 else 2]:
                        yield struct.pack('%s%d%s' % (order, len(run), form), *run)
        for x in v:
            if x >> 96:
                yield x.to_bytes(x.bit_length() + 7 >> 3, 'big')
        for m in re.finditer(r'(?:\\x[0-9a-fA-F]{2}[\s"\\]*?){16,}', t):
            yield bytes.fromhex(re.sub(r'[^0-9a-fA-F]', '', m[0]))
        for m in re.finditer(r'(?<![0-9a-zA-Z])(?:[0-9a-fA-F]{2}[\s:]?){16,}', t):
            yield bytes.fromhex(re.sub(r'[\s:]', '', m[0]))
        for m in re.finditer(r'[A-Za-z0-9+/]{24,}', t):
            for k in range(4):
                b = m[0][k:]
                yield base64.b64decode(b[:len(b) & -4])


def has_key(text):
    # the key has no three zeros in a row: small numbers in wide words need no look
    return any(hashlib.sha256(b[k:k + 16]).hexdigest()[:16] in KEY for whole in hidden_bytes(text)
               for b in re.split(b'\0{3,}', whole) for k in range(len(b) - 15))


def asm_text(path, text):
    """the lines of a source which hold assembly. A variable bound to a register and the symbol name of a declaration are none; the files
    of WHOLE may have functions which are assembly from the first instruction to the last, but nothing inside a C body"""
    text = re.sub(r'"(?:\\.|[^"\\\n])*"|/\*.*?\*/|//[^\n]*',
                  lambda m: m[0] if m[0][0] == '"' else re.sub(r'[^\n]', ' ', m[0]), text, flags=re.S)
    code = re.sub(r'"(?:\\.|[^"\\\n])*"', lambda m: '"%s"' % ('_' * (len(m[0]) - 2)), text)          # strings without braces
    depth, start, whole = 0, 0, path in WHOLE
    for m in re.finditer(r'[{};]|^[ \t]*#(?:[^\n\\]|\\.|\\\n)*|\b(?:asm|__asm__|__asm)\b|"_*"', code, re.M):
        if m[0] in '{};':
            depth += {'{': 1, '}': -1}.get(m[0], 0)
            start = m.end()
        elif m[0].lstrip()[:1] == '#':
            directive = text[m.start():m.end()]
            if start == m.start() or not code[start:m.start()].strip():
                start = m.end()
            if (ASM.search(directive) or INSTRUCTION.search(directive)) and not BINDS.search(directive) and not whole:
                yield text.count('\n', 0, m.start()) + 1
        elif m[0][0] == '"':
            if INSTRUCTION.match(text[m.start():m.end()]) and not (whole and not depth):
                yield text.count('\n', 0, m.start()) + 1
        else:
            before, after = code[start:m.start()].strip(), text[m.end():]
            name = re.match(r'\s*\(\s*"([\w$.]+)"\s*\)', after) or before[:7] == 'extern ' and re.match(r'\s*\(\s*([A-Z_]+)\s*\)\s*;', after)
            if name and (re.match(r'(static\s+)?register\b', before) and name[1][0] == '$' or not depth and re.search(r'\w[\s*]+\w+.*$', before, re.S)
                         and not re.match(r'(asm|__asm__|__asm)\b', before)):
                continue
            if not (whole and not depth):
                yield text.count('\n', 0, m.start()) + 1


def main():
    files = subprocess.run(['git', 'ls-files', '-z'], capture_output=True, encoding='utf-8', check=True).stdout.split('\0')[:-1]
    units = set((open('config/units.txt').read() + open('config/data_only_tus.txt').read()).split())
    sources = {p: re.split(r'[/.]', p)[2] for p in files if re.match(r'src/(curated/\w+\.cpp|zlib/\w+\.c)$', p)}
    bad = ['%s: in the unit list, but it has no source' % u for u in sorted(units - set(sources.values()))]
    unchanged = {'sdk/' + r['file'] for r in csv.DictReader(open('sdk/files.csv')) if r['kind'] == 'public source'}
    code = b''
    if os.path.exists(GAME):
        code = open(GAME, 'rb').read()[0x80:0x80 + 0x3b5680 - 0x100000]
    for p in files:
        with open(p, 'rb') as f:
            data = f.read()
        if p in sources and sources[p] not in units:
            bad.append('%s: not in config/units.txt' % p)
        if b'\0' in data or p.startswith(('build/', 'compiler/')) or (BINARY.search(p) and not PUBLIC_ASM.fullmatch(p)):
            bad.append('%s: a binary, or a file of the game or a compiler' % p)
            continue
        if p != ME:
            for what, found in (('a path of somebody\'s computer', PATHS.search(data)),
                                ('names a tool or note which is not part of the project', TOOLS.search(data))):
                if found:
                    bad.append('%s:%d: %s: %s' % (p, data.count(b'\n', 0, found.start()) + 1, what, found[0].decode()))
        text = data.decode('utf-8', 'replace')
        if p.startswith(('src/', 'sdk/', 'include/')):
            m = CODE_WORDS.search(text) or BLOB.search(text)
            if m:
                bad.append('%s:%d: raw words in place of source' % (p, text.count('\n', 0, m.start()) + 1))
            if code:
                bad += ['%s:%d: an array with the code of the original' % (p, n) for n, v in arrays(text) if is_code(v, code)]
        if re.match(r'(src|sdk)/.*\.(c|cpp|cc|cxx)$', p) and p not in unchanged:
            bad += ['%s:%d: assembly in a C source: give the operation a name in a header' % (p, n) for n in asm_text(p, text)]
        if has_key(text):
            bad.append('%s: the RSA key of the executable: it belongs in inputs/, not in the repository' % p)
        try:
            if p.endswith('.py'):
                ast.parse(data, p)
            elif p.endswith('.json'):
                json.loads(data)
        except ValueError as e:
            bad.append('%s: %s' % (p, e))
        except SyntaxError as e:
            bad.append('%s:%s: %s' % (p, e.lineno, e.msg))
    listed = list(csv.DictReader(open('sdk/files.csv')))
    named = {'sdk/' + r['file'] for r in listed}
    ports = {'sdk/newlib/string/strings_portable.c'}      # C for other machines only, not in this build
    bad += ['%s: in sdk/files.csv, but not in the repository' % p for p in sorted(named - set(files))]
    bad += ['%s: not in sdk/files.csv' % p for p in sorted(set(files) - ports)
            if re.match(r'sdk/.*\.(c|cpp)$', p) and p not in named and not p.startswith('sdk/data/')]
    bad += ['sdk/files.csv: %s' % x for x in sorted({r['compiler'] for r in listed} - COMPILERS)]
    bad += ['sdk/files.csv: %s: another compiler through a flag' % f for f in
            sorted({r['file'] for r in listed if re.search(r'(^| )-B', r['flags'])})]
    for r in {r['file']: r for r in listed if r['kind'] != 'public source'}.values():
        if 'sdk/' + r['file'] in files:
            first = open('sdk/' + r['file'], encoding='utf-8', errors='replace').readline().split()
            if first != ['//', 'cc:', r['compiler']] + r['flags'].split():
                bad.append('sdk/%s: its first line and sdk/files.csv give other flags' % r['file'])
    r = subprocess.run([sys.executable, 'tools/progress.py', '--check'], capture_output=True, text=True)
    if r.returncode:
        bad.append((r.stdout + r.stderr).strip()[-300:])
    print('%d files, %d problems' % (len(files), len(bad)))
    print('\n'.join(bad))
    return bool(bad)


if __name__ == '__main__':
    sys.exit(main())
