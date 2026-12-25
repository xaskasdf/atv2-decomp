#!/usr/bin/env python3
"""What `make` runs, in one process: compile the game and the libraries, link and compare them, write the executable, the
tables in config/ and the figures in README.md. Only what changed is done again (tools/objcache.py).

    python3 tools/build_all.py OUT_ELF

With KEY=generated or KEY=FILE in the environment the RSA key is another one than the original's (docs/rsa_key.md). That
build is compared with the original as it would be with this key, and leaves config/ and README.md alone."""
import contextlib
import hashlib
import os
import sys
import time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
OBJ = os.environ.setdefault('OUT_DIR', 'build/obj')
START = time.time()


def step(name):
    print('--- %s (%.0f s)' % (name, time.time() - START), flush=True)


def own_key(which, path):
    """compare a build with another key and the original file, byte by byte"""
    import build
    import rsa_key
    ours, there = open(path, 'rb').read(), open(build.ELF_PATH, 'rb').read()
    first = rsa_key.OFFSET + rsa_key.ADDRESS - rsa_key.BASE
    differ = [k for k in range(min(len(ours), len(there))) if ours[k] != there[k]]
    outside = [k for k in differ if not first <= k < first + rsa_key.SIZE]
    print('%s: SHA-256 %s, built with KEY=%s' % (path, hashlib.sha256(ours).hexdigest(), which))
    if len(ours) != len(there) or outside:
        print('it differs from the original outside the key: %d bytes, first at 0x%x of the file'
              % (len(outside), (outside or [min(len(ours), len(there))])[0]))
        return True
    print('NOT the original, by design: %d of the %d bytes of the key at 0x%x differ, and nothing else' % (len(differ), rsa_key.SIZE, rsa_key.ADDRESS)
          if differ else 'this is the original\'s key: the file is identical to the original')
    print('%.0f s' % (time.time() - START))
    return False


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    import check_all
    import curated_baseline
    import link_map
    import progress
    import rsa_key
    which = os.environ.get('KEY')
    key = rsa_key.prepare(which)
    os.makedirs(OBJ, exist_ok=True)
    step('game: compile')
    with open('build/compile.txt', 'w') as f, contextlib.redirect_stdout(f):
        _, errors = curated_baseline.main()
    if errors:
        sys.exit(open(OBJ + '/errors.txt').read())
    step('game: link')
    import relink
    units = relink.link_units(OBJ)
    relink.check(units)
    step('libraries, and the executable')
    original = relink.CHECK['orig']
    if which:
        relink.CHECK['orig'] = rsa_key.replaced(original, key)
    same = relink.image(units, sys.argv[1], capture=None if which else link_map.LinkMap())
    step('result')
    bad, taken = check_all.report()
    if which:
        return own_key(which, sys.argv[1]) or bad or not same
    if same:
        progress.main(['--write'])
    sha = hashlib.sha256(open(sys.argv[1], 'rb').read()).hexdigest()
    print('%s: SHA-256 %s, %s; %s' % (sys.argv[1], sha, 'the original\'s' if sha == link_map.ELF_SHA else 'NOT the original\'s',
                                      '%d bytes are copied from the original' % taken if taken else 'all of it from source'))
    print('%.0f s' % (time.time() - START))
    return bad or not same or sha != link_map.ELF_SHA


if __name__ == '__main__':
    sys.exit(main())
