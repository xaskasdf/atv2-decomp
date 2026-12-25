#!/usr/bin/env python3
"""Check what the repository does not include: your executable, the compilers and wibo."""
import hashlib
import os
import shutil
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import build  # noqa: E402
import derive_compiler as derive  # noqa: E402
import rsa_key  # noqa: E402

GAME = 'config/SCUS_972.11', '11b80faea827c5550df607d24c8c4f38a9e44cf55e3ecac9e1daeb3aca9d7c49'
MWCC = 'compiler/mwcps2-3.0.3-020716/mwccps2.exe', 'c894c769efbce7938f7c334ee408e6e3c1fae2da033e02cbdecfe9f88210f236'
# folder, version, SHA-256 of cc1 and of the assembler
GCC = (('ee-gcc2.96', '2.96-ee-001003-1',
        '59ec92b3f9f3513e0633331af304733e3094de30884e662a8cb584a51c1c42b5',
        'b8cfdb6ecb6931642914020f92a62e653378f57230eed4895f69afa050d47b5e'),
       ('ee-gcc2.9-991111', '2.9-ee-991111',
        '548c962776e6d01ea0e83a08dc8ea99b87eb7b77bcfd2350d5bce7dc9395398d',
        '82e98546816d6d97ede5cda29deff86bb0c93b9fa456dd6a50520475bee39ff3'),
       ('ee-gcc2.9-991111-01', '2.9-ee-991111-01',
        'b9aef69f93efb949f15ea58189e8eef4a002b9fe4de5d3fcf89c34e1244ec026',
        '296af123052ee39d175e5b3254102aafca105d4f6e975b351a13867f59b04019'))


def file_problem(file, what):
    path, sha = file
    if not os.path.isfile(path):
        return 'missing: ' + what
    got = hashlib.sha256(open(path, 'rb').read()).hexdigest()
    return '' if got == sha else 'a different file (SHA-256 %s, expected %s)' % (got, sha)


def key_problem(which):
    if which == 'generated' and not os.path.exists(rsa_key.GENERATED):
        return ''                                          # the build makes it
    path = {'': rsa_key.ORIGINAL, 'generated': rsa_key.GENERATED}.get(which, which)
    if not os.path.isfile(path):
        return 'missing: ' + (rsa_key.HOW if not which else 'KEY names it')
    with open(path, 'rb') as f:
        key = f.read()
    if not which and hashlib.sha256(key).hexdigest() != rsa_key.KEY_SHA:
        return 'not the original\'s key: move it away and run ' + rsa_key.HOW
    return rsa_key.problem(key) or ''


def run_problem(cmd):
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=20)
    except OSError as e:
        return 'does not run here (%s)' % e
    return '' if r.returncode == 0 else 'does not run: ' + (r.stdout + r.stderr).strip()[:200]


def wibo_problem():
    path = shutil.which(build.WIBO)
    if not path:
        return 'missing or not executable: download it, chmod +x, or set WIBO to its path'
    return run_problem([path, '--version'])


def gcc_problem(folder, version, cc1, assembler):
    top = 'compiler/%s/' % folder
    if not os.path.isdir(top):
        return 'missing: run make compilers'
    for path, sha in ((top + 'lib/gcc-lib/ee/%s/cc1' % version, cc1), (top + 'ee/bin/as', assembler)):
        problem = file_problem((path, sha), path)
        if problem:
            return problem + '; delete the folder and run make compilers'
    problem = run_problem([top + 'bin/ee-gcc', '-dumpversion'])
    return problem + '; it is a 32-bit program: sudo apt install libc6-i386' if problem else ''


bad = 0
KEY = os.environ.get('KEY', '')
checks = [(GAME[0], file_problem(GAME, 'put the executable from your NTSC-U disc there')),
          (MWCC[0], file_problem(MWCC, 'put mwccps2.exe 3.0.3 build 020716 there')),
          (derive.ZLIB[0][0], file_problem(derive.ZLIB[0], 'put mwccmips.exe 2.3 build 991202 there')),
          (derive.ZLIB[1][0], file_problem(derive.ZLIB[1], 'run python3 tools/derive_compiler.py')),
          (derive.RUNTIME[1][0], file_problem(derive.RUNTIME[1], 'run python3 tools/derive_compiler.py')),
          (build.WIBO, wibo_problem()),
          ('g++', run_problem(['g++', '--version']) and 'missing: sudo apt install g++'),
          ('RSA key: ' + (KEY or rsa_key.ORIGINAL), key_problem(KEY))]
for name, problem in checks + [('compiler/' + g[0], gcc_problem(*g)) for g in GCC]:
    print('%-4s %s%s' % ('BAD' if problem else 'ok', name, ': ' + problem if problem else ''))
    bad += bool(problem)
if bad:
    print('\nSee docs/setup.md.')
sys.exit(bool(bad))
