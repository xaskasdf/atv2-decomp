# ATV Offroad Fury 2 (PS2) decompilation

[![check](https://github.com/xaskasdf/atv2-decomp/actions/workflows/check.yml/badge.svg)](https://github.com/xaskasdf/atv2-decomp/actions/workflows/check.yml)

This is my matching decompilation of `SCUS_972.11`, the NTSC-U executable of *ATV Offroad Fury 2* (Rainbow Studios).
I reconstructed the game and engine from scratch in C, C++ and assembly using the original binary as my reference.
The project contains no proprietary source code from the game or its SDK. The public library code, including zlib,
newlib and libgcc, retains its [own licences](sdk/LICENSES.md).

The game and engine compile with Metrowerks CodeWarrior for PS2. Most of the libraries compile with the GCC builds
of the console's SDK.

## Release builds

[GitHub Actions](.github/workflows/release.yml) compiles the source at each [version tag](docs/setup.md#publishing-a-release)
and publishes two PS2 executables to [GitHub Releases](https://github.com/xaskasdf/atv2-decomp/releases).
The pipeline uses the project's link maps and never reads the original executable.

| File | RSA key | What the pipeline verifies |
| --- | --- | --- |
| `SCUS_972.11` | Original, supplied separately to the build | Byte-for-byte match with the NTSC-U executable |
| `own_key.elf` | Generated during the build | Only the 128-byte RSA key field differs |

The SHA-256 of `SCUS_972.11` is `11b80faea827c5550df607d24c8c4f38a9e44cf55e3ecac9e1daeb3aca9d7c49`.
The hash of `own_key.elf` changes with each new key. Each ELF contains the private part of its
[RSA key](docs/rsa_key.md), so treat both keys as public.

## Figures

Identical means: the same instructions once linked, with every address leading to the right place.

<!-- figures: tools/progress.py --write -->
**Game and engine**

| Written as | Functions | Identical | Bytes | Identical |
| --- | ---: | ---: | ---: | ---: |
| C or C++ | 6076 | 6076 | 1,551,140 | 1,551,140 |
| C, public source without changes (zlib, newlib, libgcc) | 58 | 58 | 30,076 | 30,076 |
| C or C++ with named hardware operations | 783 | 783 | 777,416 | 777,416 |
| instruction by instruction: not counted as C | 35 | 35 | 13,480 | 13,480 |
| whole function in assembly | 3 | 3 | 468 | 468 |
| **all** | 6955 | 6955 | 2,372,580 | 2,372,580 |

**Libraries**

| Written as | Functions | Identical | Bytes | Identical |
| --- | ---: | ---: | ---: | ---: |
| C or C++ | 1680 | 1680 | 359,860 | 359,860 |
| C, public source without changes (zlib, newlib, libgcc) | 113 | 113 | 37,116 | 37,116 |
| C or C++ with named hardware operations | 72 | 72 | 13,972 | 13,972 |
| instruction by instruction: not counted as C | 65 | 65 | 9,292 | 9,292 |
| system call stub | 161 | 161 | 2,576 | 2,576 |
| whole function in assembly | 8 | 8 | 1,372 | 1,372 |
| assembly, public source (newlib), 8 of 12 with small changes | 12 | 12 | 3,524 | 3,524 |
| **all** | 2111 | 2111 | 427,712 | 427,712 |

**Derived compilers**

No released build is known which gives all of these functions, so they are compiled with changed copies of released
ones (`tools/derive_compiler.py`). They are in the tables above too. That builds like these existed is an inference.

| Functions | Compiler | Identical | With one released build | With the better of two |
| --- | --- | ---: | ---: | ---: |
| zlib 1.0, unmodified source, in the game | 2.3 (991202) and three rules | 58 of 58 | 28 (2.3-991202) | 33 (and 2.3.3-000906) |
| C++ runtime, in the libraries | 3.0.3 (020716) with one limit changed | 43 of 43 | 40 (3.0.1-020123) | 42 (and 3.0.3-020716) |

**Flags chosen by us**

These flags keep the original's instructions as they are. It is not known that the original was built with them.

- `sdk/libmpeg/mckernel.c`: `-ftrapv`
- `sdk/scert/crypto/largeint_asm.c`: `-fno-delayed-branch`, `-fcall-used-16`, `-fcall-used-17`, `-fcall-used-18`, `-fcall-used-20`, `-fcall-used-21`, `-fcall-used-22`, `-fcall-used-23`
<!-- end of figures -->

How the functions are written (the rule is `category()` in `tools/asm_share.py`, the same for the game and the libraries):

- **With named hardware operations**: C which also uses operations of a header (for the game mostly `include/curated/*_ops.h`, `vu0.h`, `v4.h`; for the libraries `sdk/include/hw.h`,
  `mmi.h`, `vu0.h`) for what the language cannot say. The assembly is in those headers. An operation is one instruction or a block with one purpose, some of them
  long; the game's have the same in C beside them, and `tools/test_ops.py` compares the two in a model of the processor.
- **Instruction by instruction**: written in C syntax, but not counted as C. The source fixes registers (a variable bound to a register, or
  a register `$vf1` to `$vf31` named in an operation), and half or more of the instructions come from operations, or half or more of the variables are bound.
- **System call stub**: nothing but one `syscall`.
- **Whole function in assembly**: no C body. The 12 string functions of newlib have a row of their own: their author published them as assembly.

Besides the functions, the source gives the 164 static initializers and the 66 VU1 microprograms.

Identical bytes do not prove identical source. Names come from the game's own strings and class information where they
exist, from public code for the known library functions, and are ours otherwise. About ten functions of the game hold a
statement that gives the right bytes but is only a guess; comments say so where it is known. What is not proven about the
libraries is in [sdk/README.md](sdk/README.md).

## Building

The local `make` build uses your own `SCUS_972.11` to place literals and compare the result. The source tree contains
neither the executable nor the compilers.

You need Linux or WSL on x86-64, Python 3, your own `SCUS_972.11`, the original compilers of the game (`mwccps2.exe` 3.0.3
build 020716, and for zlib `mwccmips.exe` 2.3 build 991202) and [wibo](https://github.com/decompals/wibo) to run them. The GCC builds for the libraries are downloaded.
**[Setting up from scratch](docs/setup.md)** goes through each step, from installing WSL to changing a function.

With those in place:

```sh
make compilers               # download the GCC builds, once
make key                     # write the RSA key of your executable to inputs/, once
make check-setup             # is everything there, and the right version?
make                         # compile, link, compare, and build build/SCUS_972.11
make unit U=Icon             # compile and compare one unit of the game
make unit U=libpad/libpad.c  # or one file of the libraries
```

The default `make` build fails unless every function of the game is identical, every library function outside
`config/sdk_open.txt` is, and the executable has the original's hash. Use `make KEY=generated` to build the second
variant locally with a key of your own.

## Layout

- `src/curated`, `include/curated`: the game and engine, one file per original unit
- `src/vu`: the VU1 microprograms, for `tools/vu1asm.py`
- `src/zlib`: zlib 1.0, unmodified, which is linked in the game's part of the executable; `config/zlib.csv` gives its addresses
- `sdk`: the libraries; `files.csv` lists each function with its file, compiler and flags
- `config`: function addresses and sizes, symbol names, the results of the last build
- `tools`: the build, the linkers (`relink.py` for the game, `sdk_link.py` for the libraries) and the checks
- `docs/setup.md`: setup, everyday work and common errors
- `docs/rsa_key.md`: how the game uses its RSA key and how to build with one of your own

Some library files are public code under their own licences: see [sdk/LICENSES.md](sdk/LICENSES.md). zlib's is in
`src/zlib/zlib.h`.

This is a fan project, not affiliated with or endorsed by the game's owners.
