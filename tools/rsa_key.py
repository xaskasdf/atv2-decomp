#!/usr/bin/env python3
"""The RSA key which the executable carries (docs/rsa_key.md). It is not in this repository: the build reads it from a file.

    python3 tools/rsa_key.py extract EXECUTABLE [FILE]   write the original's key, for `make`; FILE: inputs/rsa_key.bin
    python3 tools/rsa_key.py generate [FILE]             make a new key, for `make KEY=generated`; FILE: inputs/rsa_key_generated.bin
    python3 tools/rsa_key.py check [FILE]                is this a key, and does the library's own code work with it

A key file has 128 bytes, as they stand at 0x414430: the public modulus and the private exponent, 512 bits each, the
lowest byte first. The public exponent is 17, a constant of the library. No command prints a key."""
import ctypes
import hashlib
import math
import os
import secrets
import subprocess
import sys
import tempfile

ADDRESS, SIZE, HALF = 0x414430, 128, 64
BASE, OFFSET = 0x100000, 0x80                              # where the executable's only segment is loaded, and its place in the file
GAME_SHA = '11b80faea827c5550df607d24c8c4f38a9e44cf55e3ecac9e1daeb3aca9d7c49'
KEY_SHA = '395c065e14a0adc9d05392d9c059843b156177fb5f5d9eb0e5ed22c5d3eecdee'
ORIGINAL, GENERATED = 'inputs/rsa_key.bin', 'inputs/rsa_key_generated.bin'
INCLUDES = 'build/rsa_key'                                 # what sdk/data/rt.c includes
E = 17
CRYPTO = 'sdk/scert/crypto/'
HOW = 'python3 tools/rsa_key.py extract config/SCUS_972.11'


def sha(b):
    return hashlib.sha256(b).hexdigest()


def number(b):
    return int.from_bytes(b, 'little')


def parts(key):
    """modulus, private exponent"""
    return number(key[:HALF]), number(key[HALF:])


# ---- files ----------------------------------------------------------------------------------------------------------
def write_private(path, data):
    """a new file which only its owner can read; never over another one"""
    os.makedirs(os.path.dirname(path) or '.', exist_ok=True)
    with os.fdopen(os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), 'wb') as f:
        f.write(data)


def load(path):
    """the bytes of a key file; exits when they cannot be a key"""
    with open(path, 'rb') as f:
        key = f.read(SIZE + 1)
    why = problem(key)
    if why:
        sys.exit('%s: %s' % (path, why))
    return key


def problem(key):
    """why these bytes are no key, or None"""
    if len(key) != SIZE:
        return 'not a key: it must have %d bytes' % SIZE
    n, d = parts(key)
    if n.bit_length() != 8 * HALF or not n & 1 or not 1 < d < n:
        return 'not a key: the modulus must be odd and have 512 bits, the exponent must be smaller'
    if any(pow(pow(m, d, n), E, n) != m for m in (2, 3, 0x10001, n - 2)):
        return 'the two halves do not belong together'
    return None


def choose(which):
    """the file for KEY: nothing: the original's; `generated`: our own, made the first time; else a path"""
    if not which:
        if not os.path.exists(ORIGINAL):
            sys.exit('%s is missing: %s   (or make KEY=generated, see docs/rsa_key.md)' % (ORIGINAL, HOW))
        if sha(load(ORIGINAL)) != KEY_SHA:
            sys.exit('%s is not the original\'s key: %s, or use it with make KEY=%s' % (ORIGINAL, HOW, ORIGINAL))
        return ORIGINAL
    if which == 'generated':
        if not os.path.exists(GENERATED):
            generate(GENERATED)
        return GENERATED
    if not os.path.exists(which):
        sys.exit('KEY=%s: no such file' % which)
    return which


def prepare(which):
    """write the two lists of numbers which sdk/data/rt.c includes -> the key"""
    key = load(choose(which))
    os.makedirs(INCLUDES, exist_ok=True)
    for name, half in (('modulus', key[:HALF]), ('exponent', key[HALF:])):
        path = '%s/%s.inc' % (INCLUDES, name)
        text = ''.join('0x%02x,%s' % (b, '\n' if i % 16 == 15 else ' ') for i, b in enumerate(half))
        if not os.path.exists(path) or open(path).read() != text:
            tmp = '%s.%d' % (path, os.getpid())
            write_private(tmp, text.encode())
            os.replace(tmp, path)
    return key


def replaced(image, key, base=BASE):
    """an image of the program which starts at base, with another key"""
    o = ADDRESS - base
    return image[:o] + key + image[o + SIZE:]


# ---- the library's own arithmetic -----------------------------------------------------------------------------------
STUB = '''#include "lint.h"
/* what the arithmetic needs from other files; the random numbers and tables are only for making keys, not used here */
const LargeInt g_lint_zero = {{0}}, g_lint_small_primes_a = {{1}}, g_lint_small_primes_b = {{1}};
const u32 g_lint_wheel[128] = {0};
char g_lint_seeded = 1;
const u8 g_rsa_public_exponent[64] = {17}, g_rsa_public_exponent_blocks[64] = {17};
void RandomStart(u32 seed) {}
u32 RandomNext(void) { return 0; }
LargeInt primeFromTable(void) { return g_lint_zero; }
'''


def library_agrees(key, count=2000):
    """sign and check random messages with the library's code (its C version, built for this machine) and compare with
    exact arithmetic. Its remainder can be wrong, or never end, for some rare numbers: a key which meets one is no good"""
    n, d = parts(key)
    with tempfile.TemporaryDirectory() as tmp:
        with open(tmp + '/stub.c', 'w') as f:
            f.write(STUB)
        cmd = ['cc', '-O2', '-w', '-std=gnu89', '-fno-strict-aliasing', '-fno-builtin', '-shared', '-fPIC', '-DSDK_PORTABLE',
               '-I' + CRYPTO, '-o', tmp + '/rsa.so', tmp + '/stub.c'] + [CRYPTO + f for f in ('largeint.c', 'largeint_asm.c', 'rsa.c')]
        try:
            r = subprocess.run(cmd, capture_output=True, text=True)
        except FileNotFoundError:
            sys.exit('a C compiler for this machine is needed to try the key: sudo apt install gcc')
        if r.returncode:
            sys.exit('the library does not compile for this machine:\n' + r.stderr)
        child = os.fork()                                  # it may never end
        if child == 0:
            import signal
            signal.alarm(100)
            good = False
            try:
                good = agrees(ctypes.CDLL(tmp + '/rsa.so'), key, n, d, count)
            finally:
                os._exit(0 if good else 1)
        return os.waitpid(child, 0)[1] == 0


def agrees(lib, key, n, d, count):
    out, back = ctypes.create_string_buffer(HALF), ctypes.create_string_buffer(HALF)
    modulus, exponent = key[:HALF], key[HALF:]
    for i in range(count):
        # what the game signs is a SHA-1 hash followed by zeros; every other message uses all the bits
        text = secrets.token_bytes(20) + bytes(44) if i % 2 else secrets.randbelow(n).to_bytes(HALF, 'little')
        lib.rsaApplyBlocks(modulus, exponent, text, out, HALF)
        if number(out.raw) != pow(number(text), d, n):
            return False
        lib.rsaEncryptBlocks(modulus, out, back, HALF)
        if back.raw != text:
            return False
    return True


# ---- a new key ------------------------------------------------------------------------------------------------------
def is_prime(n):
    if any(n % p == 0 for p in (3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37)):
        return False
    s = (n - 1 & 1 - n).bit_length() - 1
    for _ in range(64):                                    # Miller and Rabin
        x = pow(2 + secrets.randbelow(n - 3), n - 1 >> s, n)
        if x in (1, n - 1):
            continue
        for _ in range(s - 1):
            x = x * x % n
            if x == n - 1:
                break
        else:
            return False
    return True


def random_prime():
    """256 bits with the two highest set, as the library's lintRandomPrime() makes them: the product then has 512"""
    while True:
        p = secrets.randbits(254) | 3 << 254 | 1
        if math.gcd(E, p - 1) == 1 and is_prime(p):
            return p


def new_key():
    """as the library's rsaMakeKeys(): d is the inverse of 17 modulo (p - 1) * (q - 1); but the primes come from the
    system's generator for secrets"""
    p = q = random_prime()
    while p == q:
        q = random_prime()
    return (p * q).to_bytes(HALF, 'little') + pow(E, -1, (p - 1) * (q - 1)).to_bytes(HALF, 'little')


def generate(path):
    if os.path.exists(path):
        sys.exit('%s exists: move it away first, a lost key cannot be made again' % path)
    key = new_key()
    while problem(key) or not library_agrees(key):
        print('this key meets a fault of the library\'s arithmetic: another one')
        key = new_key()
    write_private(path, key)
    print('%s: a new key, tried with the library\'s code. Keep it to yourself: it holds the private half' % path)


# ---- commands -------------------------------------------------------------------------------------------------------
def extract(executable, path):
    with open(executable, 'rb') as f:
        data = f.read()
    if sha(data) != GAME_SHA:
        sys.exit('%s: a different file, not the NTSC-U SCUS_972.11' % executable)
    key = data[OFFSET + ADDRESS - BASE:][:SIZE]
    if sha(key) != KEY_SHA:
        sys.exit('%s: the key is not where it should be' % executable)
    if os.path.exists(path):
        if open(path, 'rb').read() != key:
            sys.exit('%s exists and is another key: move it away first' % path)
    else:
        write_private(path, key)
    print('%s: the original\'s key, SHA-256 as expected' % path)


def main():
    v = sys.argv[1:]
    here = os.getcwd()
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    v[1:] = [os.path.join(here, x) for x in v[1:]]         # paths are the caller's
    if v[:1] == ['extract'] and len(v) in (2, 3):
        extract(v[1], v[2] if len(v) > 2 else ORIGINAL)
    elif v[:1] == ['generate'] and len(v) in (1, 2):
        generate(v[1] if len(v) > 1 else GENERATED)
    elif v[:1] == ['check'] and len(v) in (1, 2):
        path = v[1] if len(v) > 1 else ORIGINAL
        if not os.path.exists(path):
            sys.exit('%s is missing' % path)
        key = load(path)
        if not library_agrees(key):
            sys.exit('%s: the library\'s arithmetic fails with this key' % path)
        print('%s: %s; 2000 messages signed and checked with the library\'s code' % (
            path, 'the original\'s key' if sha(key) == KEY_SHA else 'a good key, not the original\'s'))
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
