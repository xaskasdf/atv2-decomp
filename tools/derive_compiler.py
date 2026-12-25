#!/usr/bin/env python3
"""Make the two derived compilers in compiler/ from released ones: python3 tools/derive_compiler.py

They are NOT compilers which Metrowerks released. Each is a released build with a small change, and gives code which no
released build gives. That a build like it existed is an inference from that code; nobody here has seen one, and the real
one may differ in ways which these functions do not show. tools/progress.py counts their functions apart. No compiler
belongs in the repository, only this script and tools/zlib_compiler.c.

1. compiler/mwcps2-2.3-zlib, for src/zlib (58 functions, 30076 bytes)

Made from 2.3 of December 2 1999 (mwcps2-2.3-991202), which you supply. Unmodified zlib 1.0 with
-O4,p -enum min -str readonly, and how many functions are identical to the game's:

    28 of 58     6096 bytes   2.3-991202
    18 of 58     3032 bytes   2.3.3-000906
    33 of 58     7468 bytes   the better of these two for each function
    13 of 58      944 bytes   2.4-001213
     4 of 58      376 bytes   3.0b22-011126, -020123 and -020716
     2 of 58       92 bytes   3.0b22-020926
     0 of 58                  ee-gcc 2.9-991111, 2.95.2-274, 2.95.3-136, 2.96 (-O2 and -O3)
    58 of 58    30076 bytes   this one

The same three rules, for all functions alike, are what 2.3-991202 lacks. 2.3.3 of September 6 2000 has them, but it
schedules, fills delay slots and allocates registers in another way. So the build is probably one from between the two.
    a < b as a condition    slt into a register of its own and bne, where 2.3-991202 uses the macro blt with $at
    #pragma alignlabel      a label in a loop starts at a multiple of 8; the nop stands before the label
    #pragma padloop         a loop of fewer than seven instructions is filled with nops before its branch.
                            Fitted to the game: only loops of one block. 2.3.3 also fills some of two or three, which
                            gives three functions other code (gen_bitlen, build_tree, huft_build).
With only some of the rules, 29 to 49 functions are identical. zlib_compiler.c is the source of the added code; ADDED is
what gcc makes of it, and `python3 tools/derive_compiler.py compile` compiles it again and compares.

2. compiler/mwcps2-3.0.3-loop8, for the four sources of the C++ runtime (sdk/runtime, 43 functions)

Made from your 3.0.3 (020716) by changing one limit. The compiler fills short loops with nops (#pragma padloop, on by
default). The routine which does it, at 0x4afe10, compares the length of the loop three times with a limit: 020716 fills
up to 7 instructions, this one up to 8. The runtime in the game was filled up to 8, also in the endless loop which the
compiler itself puts after a call of __unexpected (std::default_new_handler). Of 22 public builds none does both:
    40 of 43     3.0.1-020123    short loops as in the game, but not that endless loop
    39 of 43     3.0.3-020716    that endless loop also, but up to 7
    43 of 43     this one
With those two builds together 42 of the 43 functions are identical; only std::default_new_handler needs this one."""
import hashlib
import os
import struct
import subprocess
import sys
import tempfile

# folder, program, SHA-256 of the released build; the same of the derived one
ZLIB = (('compiler/mwcps2-2.3-991202/mwccmips.exe', 'cb17a8aaa62dd423c6d8aeced465446b3802d523e36b3e9259aaab0727e3a9e7'),
        ('compiler/mwcps2-2.3-zlib/mwccmips.exe', '573f45f1a77b1c4f4017b330b0493a5aae42a1acae5660cbf2acade42f7b6abd'))
RUNTIME = (('compiler/mwcps2-3.0.3-020716/mwccps2.exe', 'c894c769efbce7938f7c334ee408e6e3c1fae2da033e02cbdecfe9f88210f236'),
           ('compiler/mwcps2-3.0.3-loop8/mwccps2.exe', 'd064506ec06e1aa0b0778bd6321a46c093e44aa7e913e623a15eb95e2291a53e'))

# ---- zlib: a new section with the code of zlib_compiler.c, and calls which go there ---------------------------------
SOURCE = 'tools/zlib_compiler.c'
BASE, SECTION = 0x400000, 0x555000
# call at, the function it called, the one it calls now
CALLS = ((0x43318e, 0x4916f0, 0x55506f), (0x4e333a, 0x4916f0, 0x55506f),      # hook_label, two places which put a label
         (0x4341aa, 0x4a6ef0, 0x55518e),                                      # hook_layout
         (0x49496c, 0x488010, 0x5550b0),                                      # hook_less
         (0x43410c, 0x4a6e20, 0x55515b))                                      # hook_pad
# masks of flags: an alignment is neither dead nor to be moved; 2.3.3 has the same bit in the same three
MASKS = (0x49d87b, 0x4098d), (0x4a3abc, 0x40d8d), (0x4a5518, 0x108)
ALIGNMENT = 0x100000
ADDED = bytes.fromhex(
    '5557565383ec0c8b4424208b402485c074268b58048b731885f6741cf6460f10741683ec0c56b8503b4900ffd08b400283c4'
    '10395804740883c40c5b5e5f5dc30fbf5b2c83fb067fefbdc0144900bf8018490083ec0c68b8000000ffd583c4085056ffd7'
    '4383c41083fb0775e6ebc983ec0ca104c65000837828077e2183ec0c684e040000b820154900ffd0a104c650008b4018c740'
    '0c0000100883c41083ec0cff74241cb8f0164900ffd083c41cc383ec3c8b4424408b5424483dd203000074413dd603000074'
    '5e3dd0030000747283ec0452ff74244c8d44241a50b820694800ffd083c41083ec04ff7424508d442416506a2ab8407f4800'
    'ffd083c41083c43cc3817a0a0000008074f383ec04ff720eff74244c8d44241a50b8e06d4800ffd083c410ebc083ec04ff72'
    '0eff74244c8d44241a50b8106f4800ffd083c410eba583ec0452ff74244c8d44241a50b8f0684800ffd083c410eb8c83ec0c'
    '833dbcc3500000741c83ec0c6800505500b8a0854e00ffd0c705bcc350000000000083c410b8206e4a00ffd083c40cc35557'
    '565383ec1c8b2db8c1500085ed0f84a7000000bf00000000e98c000000f7c704000000743583ec0c68b8000000b8c0144900'
    'ffd083c408894424145056b880184900ffd083c4086a01ff742418b810674a00ffd083c70483c41083ec0c56b830184900ff'
    'd083c410eb08c74424080400000085db742689de8b1bf6460f4075ea8b4620663d4e047494663db20377e383c704ebdec744'
    '2408000000008b44240801c78b6d0085ed74118b5d1485db74e4c744240800000000ebbc83ec0cff74243cb8f06e4a00ffd0'
    '83c42c5b5e5f5dc3')


def zlib(code):
    pe, = struct.unpack_from('<I', code, 0x3c)
    count, = struct.unpack_from('<H', code, pe + 6)
    table = pe + 24 + struct.unpack_from('<H', code, pe + 20)[0]
    sections = [struct.unpack_from('<4I', code, table + 40 * k + 8) for k in range(count)]

    def place(address):
        return next(at + address - BASE - rva for _, rva, size, at in sections if rva <= address - BASE < rva + size)
    for at, old, new in CALLS:
        p = place(at)
        if code[p] != 0xe8 or struct.unpack_from('<i', code, p + 1)[0] != old - at - 5:
            sys.exit('unexpected bytes at 0x%x' % at)
        struct.pack_into('<i', code, p + 1, new - at - 5)
    for at, old in MASKS:
        if struct.unpack_from('<I', code, place(at))[0] != old:
            sys.exit('unexpected bytes at 0x%x' % at)
        struct.pack_into('<I', code, place(at), old | ALIGNMENT)
    added = ADDED + bytes(1024 - len(ADDED))
    struct.pack_into('<8s6I2HI', code, table + 40 * count, b'.hooks', len(added), SECTION - BASE, len(added), len(code),
                     0, 0, 0, 0, 0x60000020)
    struct.pack_into('<H', code, pe + 6, count + 1)
    struct.pack_into('<I', code, pe + 80, SECTION - BASE + 0x1000)
    code += added


def compile_added():
    """gcc and ld from binutils are needed only here"""
    with tempfile.TemporaryDirectory() as d:
        subprocess.check_call(['gcc', '-m32', '-march=i586', '-O1', '-ffreestanding', '-fno-pic', '-fno-pie',
                               '-fno-stack-protector', '-fno-asynchronous-unwind-tables', '-fcf-protection=none', '-mno-sse',
                               '-c', SOURCE, '-o', d + '/a.o'])
        subprocess.check_call(['ld', '-m', 'elf_i386', '-N', '--no-warn-rwx-segments', '-Ttext=%#x' % SECTION, '-e', '0',
                               d + '/a.o', '-o', d + '/a.elf'])
        subprocess.check_call(['objcopy', '-O', 'binary', d + '/a.elf', d + '/a.bin'])
        with open(d + '/a.bin', 'rb') as f:
            b = f.read()
    print('the same as ADDED' if b == ADDED else 'other code than ADDED (another version of gcc?):\n' + b.hex())
    return b != ADDED


# ---- the C++ runtime: one limit -------------------------------------------------------------------------------------
OLD, NEW = b'\x83\xff\x06', b'\x83\xff\x07'                # cmp edi, 6 -> cmp edi, 7; then jle: fill while it is not longer
PLACES = 0xaf2c3, 0xaf2e0, 0xaf325                         # in the file; 0x4afec3, 0x4afee0 and 0x4aff25 in memory


def runtime(code):
    for p in PLACES:
        if code[p:p + 3] != OLD:
            sys.exit('unexpected bytes at 0x%x' % p)
        code[p:p + 3] = NEW


# ---------------------------------------------------------------------------------------------------------------------
def sha(b):
    return hashlib.sha256(b).hexdigest()


def make(source, result, change):
    (source, source_sha), (result, result_sha) = source, result
    if os.path.exists(result) and sha(open(result, 'rb').read()) == result_sha:
        return
    if not os.path.exists(source):
        sys.exit('missing: %s (docs/setup.md, section 3)' % source)
    code = bytearray(open(source, 'rb').read())
    if sha(code) != source_sha:
        sys.exit('%s is another build: SHA-256 %s, expected %s' % (source, sha(code), source_sha))
    change(code)
    if sha(code) != result_sha:
        sys.exit('the result is wrong: SHA-256 %s, expected %s' % (sha(code), result_sha))
    os.makedirs(os.path.dirname(result), exist_ok=True)
    with open(result, 'wb') as f:
        f.write(code)
    print('made %s from %s' % (result, source))


def main():
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    if sys.argv[1:] == ['compile']:
        return compile_added()
    make(*ZLIB, zlib)
    make(*RUNTIME, runtime)


if __name__ == '__main__':
    sys.exit(main())
