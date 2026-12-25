#!/usr/bin/env python3
"""Compile, compare and link only some units: python3 tools/unit.py Icon [Water ...], or files of the libraries:
python3 tools/unit.py libpad/libpad.c

The results go to build/, so the whole project's tables in config/ stay as they are."""
import csv
import os
import re
import subprocess
import sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
if any(re.search(r'/|\.c$', u) and not u.startswith('src/') for u in sys.argv[1:]):
    sys.exit(subprocess.run([sys.executable, 'tools/sdk_link.py'] + sys.argv[1:]).returncode)
units = [os.path.splitext(os.path.basename(u))[0] for u in sys.argv[1:]]
known = open('config/units.txt').read().split()
if not units or set(units) - set(known):
    sys.exit('usage: tools/unit.py UNIT...   (names from config/units.txt; unknown: %s)'
             % (' '.join(sorted(set(units) - set(known))) or 'none'))
obj, base, link = 'build/obj', 'build/unit.csv', 'build/unit_link.csv'
env = dict(os.environ, OUT_DIR=obj, OUT_CSV=base, RELINK_CSV=link, RELINK_TUS=','.join(units))
os.makedirs(obj, exist_ok=True)
subprocess.run([sys.executable, 'tools/curated_baseline.py'] + units, env=env, stdout=subprocess.DEVNULL)
errors = open(obj + '/errors.txt').read()
if errors:
    sys.exit(errors)
rows = list(csv.DictReader(open(base)))
bad = ['%s %s: %s (%s bytes, original %s, %s words differ)' %
       (r['address'], r['function'], r['status'], r['compiled_size'] or 'no', r['size'], r['diff_words'] or '?')
       for r in rows if r['status'] != 'exact']
subprocess.run([sys.executable, 'tools/relink.py', 'check', obj], env=env, check=True, stdout=subprocess.DEVNULL)
exact, linked = {r['address'] for r in rows if r['status'] == 'exact'}, list(csv.DictReader(open(link)))
bad += ['%s %s: once linked, %s %s' % (r['address'], r['function'], r['linked'], r['detail'])
        for r in linked if r['linked'] != 'linked_exact' and r['address'] in exact]
bad += ['%s %s: not linked' % (r['address'], r['function']) for r in rows
        if r['address'] in exact - {x['address'] for x in linked}]
print('%d functions, %d differ; no byte copied from the original' % (len(rows), len(bad)))
print('\n'.join(bad))
sys.exit(bool(bad))
