#!/usr/bin/env python3
"""Checks that need neither the compiler nor the game: run on every pull request."""
import ast
import json
import os
import re
import subprocess
import sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
files = subprocess.run(['git', 'ls-files', '-z'], capture_output=True, encoding='utf-8', check=True).stdout.split('\0')[:-1]
units = set((open('config/units.txt').read() + open('config/data_only_tus.txt').read()).split())
sources = {p: re.split(r'[/.]', p)[2] for p in files if re.match(r'src/curated/\w+\.cpp', p)}
bad = ['%s: in the unit list, but it has no source' % u for u in sorted(units - set(sources.values()))]
drafts = 0
for p in files:
    data = open(p, 'rb').read()
    if p in sources and (sources[p] not in units or not p.endswith('.cpp')):
        # old drafts, never compiled: allowed while they hold no function with its address
        drafts += 1
        if p.endswith('.cpp') and re.search(rb'^/\* 0x[0-9a-f]{8} \(\d+ B\)', data, re.M):
            bad.append('%s: has functions, but it is not in config/units.txt' % p)
        continue
    if b'\0' in data or p.startswith(('build/', 'compiler/')) or re.search(r'(?i)\.(exe|dll|o|elf|bin|iso)$|SCUS_972', p):
        bad.append('%s: a binary, or a file of the game or the compiler' % p)
        continue
    if re.search(rb'/home/\w|/mnt/[a-z]/Users|[A-Za-z]:[\\/]+Users[\\/]', data) and p != 'tools/check_repo.py':
        bad.append('%s: a path of somebody\'s computer' % p)
    try:
        if p.endswith('.py'):
            ast.parse(data, p)
        elif p.endswith('.json'):
            json.loads(data)
    except ValueError as e:
        bad.append('%s: %s' % (p, e))
    except SyntaxError as e:
        bad.append('%s:%s: %s' % (p, e.lineno, e.msg))
print('%d files (%d drafts that are not compiled), %d problems' % (len(files), drafts, len(bad)))
print('\n'.join(bad))
sys.exit(bool(bad))
