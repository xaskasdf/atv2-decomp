#!/usr/bin/env python3
"""Check the three things the repository does not include: your executable, the compiler and wibo."""
import hashlib
import os
import shutil
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import build  # noqa: E402

GAME = 'config/SCUS_972.11'
GAME_SHA = '11b80faea827c5550df607d24c8c4f38a9e44cf55e3ecac9e1daeb3aca9d7c49'
MWCC = 'compiler/mwcps2-3.0.3-020716/mwccps2.exe'
MWCC_SHA = 'c894c769efbce7938f7c334ee408e6e3c1fae2da033e02cbdecfe9f88210f236'


def file_problem(path, sha, what):
    if not os.path.isfile(path):
        return 'missing: put %s there' % what
    got = hashlib.sha256(open(path, 'rb').read()).hexdigest()
    return '' if got == sha else 'a different file (SHA-256 %s, expected %s)' % (got, sha)


def wibo_problem():
    path = shutil.which(build.WIBO)
    if not path:
        return 'missing or not executable: download it, chmod +x, or set WIBO to its path'
    try:
        r = subprocess.run([path, '--version'], capture_output=True, text=True, timeout=20)
    except OSError as e:
        return 'does not run here (%s)' % e
    return '' if r.returncode == 0 else 'does not run: ' + (r.stdout + r.stderr).strip()[:200]


bad = 0
for name, problem in ((GAME, file_problem(GAME, GAME_SHA, 'the executable from your NTSC-U disc')),
                      (MWCC, file_problem(MWCC, MWCC_SHA, 'mwccps2.exe 3.0.3 build 020716')),
                      (build.WIBO, wibo_problem())):
    print('%-4s %s%s' % ('BAD' if problem else 'ok', name, ': ' + problem if problem else ''))
    bad += bool(problem)
if bad:
    print('\nSee docs/setup.md.')
sys.exit(bool(bad))
