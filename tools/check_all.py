#!/usr/bin/env python3
"""Fail unless every function was compiled from source and is identical once linked, and the built image took none
of the game's code from the original. The image alone does not show it: relink.py fills what has no source."""
import csv
import os
import sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
base = list(csv.DictReader(open('config/curated_baseline.csv')))
link = list(csv.DictReader(open('config/relink.csv')))
bad = ['%(tu)s %(function)s: %(status)s' % r for r in base if r['status'] != 'exact']
bad += ['%(tu)s %(function)s: %(linked)s %(detail)s' % r for r in link if r['linked'] != 'linked_exact']
if len(link) != len(base):
    bad.append('%d functions linked of %d' % (len(link), len(base)))
bad += [' '.join(r) for r in csv.reader(open('config/relink_image.csv')) if r[0] == 'function_from_original']
print('%d functions, %d problems' % (len(base), len(bad)))
print('\n'.join(bad[:20]))
sys.exit(bool(bad) or not base)
