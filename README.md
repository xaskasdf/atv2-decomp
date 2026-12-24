# ATV Offroad Fury 2 (PS2) decompilation

[![check](https://github.com/xaskasdf/atv2-decomp/actions/workflows/check.yml/badge.svg)](https://github.com/xaskasdf/atv2-decomp/actions/workflows/check.yml)

C/C++ source that rebuilds `SCUS_972.11`, the NTSC-U executable of *ATV Offroad Fury 2* (Rainbow Studios), with the
original compiler, Metrowerks CodeWarrior for PS2.

| | |
| --- | ---: |
| Game functions identical after linking | 6954 of 6954 |
| Static initializers identical | 164 of 164 |
| VU1 microprograms assembled from source | 66 |
| Linked executable | identical, SHA-256 `11b80faea827c5550df607d24c8c4f38a9e44cf55e3ecac9e1daeb3aca9d7c49` |

## What still comes from your copy of the game

The build reads your own `SCUS_972.11`. It takes from it the SDK and middleware libraries (0x34cfc0 and up, 466,989
bytes of code and data, 13% of the image) and 5,223 bytes of data that have no source yet, and it uses it to place
literals and to compare the result. The executable and the compiler are not in this repository.

Identical bytes do not prove identical source. Names come from the game's own strings and class information where they
exist and are ours otherwise. Some routines are written in assembly (start-up, VU0 vector code, part of zlib), and about
ten functions hold a statement that gives the right bytes but is only a guess; comments say so where it is known.

## Building

You need Linux or WSL, Python 3, your own `SCUS_972.11`, the original compiler (`mwccps2.exe` 3.0.3, build 020716) and
[wibo](https://github.com/decompals/wibo) to run it. **[Setting up from scratch](docs/setup.md)** goes through each step,
from installing WSL to changing a function.

With those in place:

```sh
make check-setup        # is everything there, and the right version?
make                    # compile, link, compare, and build build/SCUS_972.11
make unit U=Icon        # compile and compare one unit
```

`make` fails unless all 6954 functions are identical and the executable has the original's hash.

## Layout

- `src/curated`, `include/curated`: the game and engine, one file per original unit
- `src/vu`: the VU1 microprograms, for `tools/vu1asm.py`
- `config`: function addresses and sizes, symbol names, the results of the last build
- `tools`: the build, the linker (`relink.py`) and the checks
- `docs/setup.md`: setup, everyday work and common errors

This is a fan project, not affiliated with or endorsed by the game's owners.
