# Libraries

Source of the libraries which are linked into the executable at 0x34cfc0 to 0x3b5630: the system libraries of the console, the C and C++ runtime, and the network libraries.
Written from the executable, except for newlib and libgcc, which are public ([LICENSES.md](LICENSES.md)).

## Folders

| Folder | What it is | Files | Functions |
|---|---|---:|---:|
| `runtime` | C++ runtime of Metrowerks: `new`, arrays, exceptions, type information | 10 | 43 |
| `libgraph` | reset of the graphics synthesizer | 1 | 4 |
| `libdma` | DMA controller | 1 | 19 |
| `libdev` | state of the vector units, for debugging | 1 | 38 |
| `libvu0` | vectors and matrices on VU0 | 1 | 41 |
| `libmpeg` | video decoder and demultiplexer | 12 | 141 |
| `libipu` | image processing unit | 2 | 7 |
| `libkernl` | system calls, threads, files, communication with the IOP; four small programs which it copies into the kernel | 26 | 409 |
| `libmrpc` | remote calls which can be used by several threads | 3 | 9 |
| `newlib` | C library; `1.8.2` holds what comes from that version, `include` the headers | 162 | 166 |
| `libcdvd` | disc drive | 2 | 40 |
| `libpad` | controllers | 1 | 30 |
| `libmtap` | multitap | 1 | 7 |
| `libmc` | memory card | 1 | 28 |
| `scert/net` | network: sockets, buffers, clock, memory | 10 | 190 |
| `scert/crypto` | large integers, RSA, stream cipher, keys, SHA | 9 | 91 |
| `scert/rt` | random numbers, locks, reliable messages over UDP | 5 | 248 |
| `scert/inc` | headers of the network libraries | 10 | 0 |
| `scert/dme` | sessions, objects and messages between consoles | 3 | 216 |
| `medius` | client of the Medius servers | 10 | 338 |
| `libeznet` | network configuration and start | 3 | 17 |
| `libgcc` | arithmetic of GCC: 64-bit integers, double | 26 | 29 |
| `data` | the variables and tables of the libraries, by library | 19 | 0 |
| `include` | headers used by several folders | 15 | 0 |

`files.csv` gives for each function its address, size, name, file, compiler and flags. Inside a file the functions are in the order of their addresses (not in `runtime/throw.cpp`, `runtime/exception.cpp`, `runtime/exception_handler.cpp`); the comment before each gives its address and size, the one behind a declaration the address of a variable.

## Figures

How many functions have which form, and how many are identical, is in the [main README](../README.md). `config/sdk_open.txt` lists the functions which
are known not to be identical, if there are any.

### What the forms mean

- **C with named hardware operations**: the function is C, and uses operations of `include/hw.h`, `mmi.h`, `vu0.h` or `eeasm.h` for what the language cannot say: a register of the coprocessors, `sync`, the cache, 128-bit values. The four comparisons of `largeint_asm.c` are here too, by the rule below, although the original has them in assembly like the rest of that file. Also counted here: 5 functions of the unchanged libgcc, whose own `longlong.h` has inline assembly for the multiplication and division.
- **Instruction by instruction** (65 functions: 2 in `libdev/libdev.c`, 34 in `libvu0/libvu0.c`, 18 in `libmpeg/mckernel.c`, 10 in `scert/crypto/largeint_asm.c`, 1 in `libkernl/kernel_alarm.c`). They have a C body, but do not count as C: the variables are bound to the registers of the original, and nearly every statement or operation is one instruction. In the original those of `libvu0`, `mckernel.c` and `largeint_asm.c` were most probably written by hand, in assembly or inline assembly:
  the leaf functions of the large integers save registers with `sq` which a C function may change freely, and leave nearly every delay slot empty; the video kernels and the functions on vectors use the 128-bit registers and VU0, which this compiler cannot use from C, and share out the registers in a way which none of the compilers tried gave. The others are here because the rule takes them in.
  For the video kernels this was tried: the eight for luma, written as one template in natural C, with five builds of the compiler and several sets of flags (27 combinations which compile). None gave one of the eight. At most 15% of the lines were the same; without the registers, comparing only the names of the instructions, 54% to 80%. That is evidence, not proof.
  What they do can be read in the portable C beside them, in the branch for `SDK_PORTABLE` (except `ReturnFromUser`, which has none).
  The rule: the source fixes registers (a variable bound to a register by number, or a register `$vf1` to `$vf31` named in an operation), and either half or more of the instructions are operations, or half or more of the function's own variables are bound (arrays and parameters do not count).
- **System call stub**: a function which is nothing but one `syscall`.
- **Whole function in assembly**: no C body. The comment of each says what was tried. The 12 string functions of newlib have a row of their own: their author published them as assembly.

The column `category` of `files.csv` gives the form of each function.

Of the identical functions, 43 come from a changed compiler, named below; the others from compilers as they were released.

With `-DSDK_PORTABLE`, for other machines, 282 of the 313 functions which are not plain C (those of libgcc not counted) are plain C or calls of functions which the port supplies.

## Compilers

The first line of each file gives compiler and flags: `// cc: 2.9+2.96 -O2 -G0`. Paths in the flags are relative to this folder. The public files do not have that line; their flags are in `files.csv`. Compile with `-nostdinc`, so that no header comes from the machine, and each file in its own folder, by its name alone and with relative paths: the length of the names changes what the compiler leaves in its memory, and that changes some code.

| Compiler | In the first line | Functions |
|---|---|---:|
| ee-gcc 2.96 (2.96-ee-001003-1) | `2.96` | 1313 |
| ee-gcc 2.9 (2.9-ee-991111), assembler of 2.96 | `2.9+2.96` | 714 |
| Metrowerks 3.0.3, build 020716, with one limit changed | `mwcc-3.0.3-loop8` | 43 |
| ee-gcc 2.9 (2.9-ee-991111-01), assembler of 2.96 | `2.9-991111-01+2.96` | 41 |

## Not proven

- **A Metrowerks compiler with one limit changed.** The C++ runtime (43 functions) is compiled with build 020716 of 3.0.3, changed so that it fills loops of up to 8 instructions, not 7 (`tools/derive_compiler.py`, which also has a table of what the public builds give). That the library was built with an unpublished build which did so is inferred.
- **The compilers in general.** They were found by comparing bytes: they are the builds which give the same code.
- **`scert/dme/dme_main.c`: headers and order chosen for the compiler.** Some headers are included there only for their effect on the compiler, not because the code needs them (`signal.h`, `locale.h`, `setjmp.h` and others).
  For a local variable whose address is taken, this cc1 reads a field in memory which it did not clear, so the code of some 20 functions depends on what it has read before: the headers, the order of the declarations, the order of the `-I`, the length of the names.
  Which headers, and in what order the declarations stand, was found by search, until all functions came out the same. It is not known to be the original's. The declarations are real and the bodies are not affected.
- **Flags chosen by us.** `libmpeg/mckernel.c` is compiled with `-ftrapv` (signed counters are then counted with `addi`), and `scert/crypto/largeint_asm.c` with `-fno-delayed-branch`, `-fcall-used-16` to `-18` and `-fcall-used-20` to `-23` (empty delay slots, no saving of those registers).
  They keep the instructions in the order of the original. They are not known to be flags of the original: those functions were most probably not C.
- **The division into files.** Few names of files are in the executable (`LargeInt.c`, `RSA.c`, `libezcnf.c`, `libezctl.c` and some more). The other limits come from the alignment, the place of strings and constants, and from what the compiler shares inside a file.
- **Names.** Those of the system libraries, newlib and libgcc are the public ones where the function was recognized. Many names in `scert` and `medius`, and those of local functions, fields and variables, are ours.
- **`scert/dme/dme_main.c`: which headers it includes, and the order of its declarations.** Both were chosen until every function was identical. The compiler reads a field which it never cleared, so some 20 functions depend on what its memory held before. The comment at the top of the file says more.
- **The string functions** (`newlib/string/*.S`) were written in assembly by their author (J. Johnston, Cygnus Solutions, 1999), and the public files are used. Four are unchanged. Eight have small changes of ours, named in each file:
  short loops written in the way which the assembler of 2.96 accepts, and some lines of `strcat.S`. That the library had these changes in its source is inferred from the bytes, those of `strcat.S` most of all: there other instructions are used, not only other spacing. The same functions in C, for other machines, are in `newlib/string/strings_portable.c`.
- Identical bytes do not prove identical source.

## The RSA key

The numbers of the key in `data/rt.c` are not in the source: it includes `build/rsa_key/modulus.inc` and `exponent.inc`, which are made from a key file.

Some files keep a function which another file gives, because the code of their other functions depends on it. `files.csv` says which one counts: `runtime/exception.cpp`.
