#!/usr/bin/env python3
"""Fail unless every function of the game was compiled from source and is identical once linked, and so is every
library function but those of config/sdk_open.txt. The image alone does not show it: relink.py fills what is missing."""
import csv
import glob
import os
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import objcache  # noqa: E402
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))


def operations():
    """tools/test_ops.py: the C of each named operation of the game does what its assembly does -> what it says, once for the same files"""
    key = objcache.of_files('tools/test_ops.py', *sorted(glob.glob('include/**/*.h', recursive=True)))
    said = objcache.found('operations', key)
    if said is None:
        r = subprocess.run([sys.executable, 'tools/test_ops.py'], capture_output=True, text=True)
        said = (r.stdout + r.stderr).strip().splitlines()
        if r.returncode:
            return [x for x in said if x.startswith('BAD')] or said[-20:] or ['tools/test_ops.py failed']
        objcache.keep('operations', key, said)
    print('named operations, their C against their assembly: ' + said[-1])
    return []


def report():
    """-> whether something is wrong, and how many bytes of the executable are copied from the original"""
    base = list(csv.DictReader(open('config/curated_baseline.csv')))
    link = list(csv.DictReader(open('config/relink.csv')))
    sdk = list(csv.DictReader(open('config/sdk_baseline.csv')))
    known = {line.split()[0] for line in open('config/sdk_open.txt') if line[0] != '#'} if os.path.exists('config/sdk_open.txt') else set()
    bad = ['%(tu)s %(function)s: %(status)s' % r for r in base if r['status'] != 'exact']
    bad += ['%(tu)s %(function)s: %(linked)s %(detail)s' % r for r in link if r['linked'] != 'linked_exact']
    if len(link) != len(base):
        bad.append('%d functions linked of %d' % (len(link), len(base)))
    bad += operations()
    left = [r for r in sdk if r['status'] != 'exact']
    bad += ['sdk/%(file)s %(function)s (%(address)s): %(status)s' % r for r in left if r['address'] not in known]
    bad += ['%s is identical now: take it out of config/sdk_open.txt' % a for a in sorted(known - {r['address'] for r in left})]
    # library code which no listed function gives: only an open function may leave a hole, about as long as itself
    starts = sorted((int(r['address'], 16), int(r['size']), r['address'] in known) for r in sdk)
    taken = 0
    for r in csv.reader(open('config/relink_image.csv')):
        if r[0] == 'function_from_original':
            taken += int(r[4])
            bad.append(' '.join(r))
        if r[0] == 'unsourced_run':
            taken += int(r[2])
            if not 0x34cfc0 <= int(r[1], 16) < 0x3b5630:
                bad.append('no source gives the %s bytes at %s' % (r[2], r[1]))
                continue
            a, end = int(r[1], 16), 0
            for start, size, is_open in starts:
                if is_open and (start <= a < start + size + 64 or end and start <= end):
                    end = start + size + 64
            if a + int(r[2]) > end:
                bad.append('no function of sdk/files.csv gives %s bytes of code at %s' % (r[2], r[1]))
    print('game: %d functions; libraries: %d functions, %d of them not identical yet; '
          '%d bytes copied from the original; %d problems' % (len(base), len(sdk), len(left), taken, len(bad)))
    print('\n'.join(bad[:20]))
    return bool(bad) or not base or not sdk, taken


if __name__ == '__main__':
    sys.exit(report()[0])
