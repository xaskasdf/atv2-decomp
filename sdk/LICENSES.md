# Licences

Most files of this folder were written from the executable. Those below come from public code, or were written with knowledge of it, and keep its notices.
This list is made by a script which reads the notices in the files. A file with parts of several origins is listed more than once.

## GNU General Public License, version 2 or later, with the permission to link

**To keep.** The notice in each file, with its paragraph on linking; COPYING.GPL beside them; the source of these files, changes marked, for whoever gets the compiled program. The permission reads: "the Free Software Foundation gives you unlimited permission to link the compiled version of this file into combinations with other programs, and to distribute those combinations without any restriction coming from the use of this file". It covers a linked program, not these source files: they stay under the GPL.

| File | Origin |
|---|---|
| `libgcc/df_to_sf.c` | fp-bit.c of GCC 2.96 (changed) |
| `libgcc/df_to_usi.c` | fp-bit.c of GCC 2.96 (changed) |
| `libgcc/div_df.c` | fp-bit.c of GCC 2.96 (changed) |
| `libgcc/fp-bit.h` | fp-bit.h of GCC 2.96 (changed) |
| `libgcc/gcc-a/fp-bit.c` | GCC, as in the ee-gcc sources, unchanged |
| `libgcc/gcc-a/libgcc2.c` | GCC, as in the ee-gcc sources, unchanged |
| `libgcc/gcc-b/fp-bit.c` | GCC, as in the ee-gcc sources, unchanged |
| `libgcc/gcc-b/fp-bit.h` | GCC, as in the ee-gcc sources, unchanged |
| `libgcc/gcc-b/libgcc2.c` | GCC, as in the ee-gcc sources, unchanged |
| `libgcc/mul_df.c` | fp-bit.c of GCC 2.96 (changed) |
| `libgcc/pack_df.c` | fp-bit.c of GCC 2.96 (changed) |
| `libgcc/pack_sf.c` | fp-bit.c of GCC 2.96 (changed) |
| `libgcc/sf_to_df.c` | fp-bit.c of GCC 2.96 (changed) |
| `libgcc/unpack_df.c` | fp-bit.c of GCC 2.96 (changed) |
| `libgcc/unpack_sf.c` | fp-bit.c of GCC 2.96 (changed) |

## GNU General Public License, version 2 or later, without a permission of its own

**To keep.** The notice in each file and COPYING.GPL. These headers are needed to build the files above. Their own notice does not name the permission to link.

| File | Origin |
|---|---|
| `libgcc/gcc-a/longlong.h` | GCC, as in the ee-gcc sources, unchanged |
| `libgcc/gcc-b/libgcc2.h` | GCC, as in the ee-gcc sources, unchanged |
| `libgcc/gcc-b/longlong.h` | GCC, as in the ee-gcc sources, unchanged |

## GNU Library General Public License, version 2 or later

**To keep.** The notice in the file (Cokus, and in it the one of Matsumoto and Nishimura), COPYING.LGPL, and a remark that the file was changed. Who gives away a program linked with it must let others relink it with a changed version (section 6 of the licence).

| File | Origin |
|---|---|
| `scert/rt/mt19937.c` | written from the executable with knowledge of the public file, see below |

## Sun Microsystems (fdlibm)

**To keep.** The notice: "Permission to use, copy, modify, and distribute this software is freely granted, provided that this notice is preserved."

| File | Origin |
|---|---|
| `newlib/include/fdlibm.h` | newlib 1.10.0, the headers |
| `newlib/math/e_acos.c` | newlib 1.10.0, unchanged |
| `newlib/math/e_log.c` | newlib 1.10.0, unchanged |
| `newlib/math/e_rem_pio2.c` | newlib 1.10.0, libm/math/e_rem_pio2.c (changed) |
| `newlib/math/e_sqrt.c` | newlib 1.10.0, unchanged |
| `newlib/math/ef_fmod.c` | newlib 1.10.0, libm/math/ef_fmod.c (changed) |
| `newlib/math/ef_pow.c` | newlib 1.10.0, libm/math/ef_pow.c (changed) |
| `newlib/math/ef_rem_pio2.c` | newlib 1.10.0, libm/math/ef_rem_pio2.c (changed) |
| `newlib/math/ef_sqrt.c` | newlib 1.10.0, libm/math/ef_sqrt.c (changed) |
| `newlib/math/fdlibm.h` | newlib 1.10.0, unchanged |
| `newlib/math/k_cos.c` | newlib 1.10.0, unchanged |
| `newlib/math/k_rem_pio2.c` | newlib 1.10.0, unchanged |
| `newlib/math/k_sin.c` | newlib 1.10.0, unchanged |
| `newlib/math/kf_cos.c` | newlib 1.10.0, unchanged |
| `newlib/math/kf_rem_pio2.c` | newlib 1.10.0, unchanged |
| `newlib/math/kf_sin.c` | newlib 1.10.0, unchanged |
| `newlib/math/s_copysign.c` | newlib 1.10.0, unchanged |
| `newlib/math/s_cos.c` | newlib 1.10.0, unchanged |
| `newlib/math/s_fabs.c` | newlib 1.10.0, unchanged |
| `newlib/math/s_finite.c` | newlib 1.10.0, unchanged |
| `newlib/math/s_floor.c` | newlib 1.10.0, unchanged |
| `newlib/math/s_isnan.c` | newlib 1.10.0, unchanged |
| `newlib/math/s_ldexp.c` | newlib 1.10.0, unchanged |
| `newlib/math/s_modf.c` | newlib 1.10.0, unchanged |
| `newlib/math/s_scalbn.c` | newlib 1.10.0, unchanged |
| `newlib/math/s_sin.c` | newlib 1.10.0, unchanged |
| `newlib/math/sf_atan.c` | newlib 1.10.0, libm/math/sf_atan.c (changed) |
| `newlib/math/sf_copysign.c` | newlib 1.10.0, unchanged |
| `newlib/math/sf_cos.c` | newlib 1.10.0, unchanged |
| `newlib/math/sf_fabs.c` | newlib 1.10.0, unchanged |
| `newlib/math/sf_floor.c` | newlib 1.10.0, libm/math/sf_floor.c (changed) |
| `newlib/math/sf_scalbn.c` | newlib 1.10.0, libm/common/sf_scalbn.c (changed) |
| `newlib/math/sf_sin.c` | newlib 1.10.0, unchanged |
| `newlib/math/w_acos.c` | newlib 1.10.0, libm/math/w_acos.c (changed) |
| `newlib/math/w_log.c` | newlib 1.10.0, libm/math/w_log.c (changed) |
| `newlib/math/wf_fmod.c` | newlib 1.10.0, libm/math/wf_fmod.c (changed) |
| `newlib/math/wf_pow.c` | newlib 1.10.0, libm/math/wf_pow.c (changed) |

## David M. Gay, AT&T

**To keep.** The entire notice, in all copies and in the documentation: "Permission to use, copy, modify, and distribute this software for any purpose without fee is hereby granted, provided that this entire notice is included".

| File | Origin |
|---|---|
| `newlib/include/mprec.h` | newlib 1.10.0, the headers |
| `newlib/include/vfieeefp.h` | newlib 1.10.0, the headers |
| `newlib/stdlib/dtoa.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/mprec.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/mprec.h` | newlib 1.10.0, unchanged |
| `newlib/stdlib/strtod.c` | newlib 1.8.2, libc/stdlib/strtod.c (changed) |

## University of California, Berkeley, the short form

**To keep.** The notice and its paragraph, in the source and also in the documentation of a binary: the software "was developed by the University of California, Berkeley".

| File | Origin |
|---|---|
| `newlib/include/floatio.h` | newlib 1.10.0, the headers |
| `newlib/include/fvwrite.h` | newlib 1.10.0, the headers |
| `newlib/include/local.h` | newlib 1.10.0, the headers |
| `newlib/include/stdio.h` | newlib 1.10.0, the headers |
| `newlib/stdio/fflush.c` | newlib 1.10.0, unchanged |
| `newlib/stdio/findfp.c` | newlib 1.10.0, unchanged |
| `newlib/stdio/fread.c` | newlib 1.10.0, unchanged |
| `newlib/stdio/fvwrite.c` | newlib 1.10.0, unchanged |
| `newlib/stdio/fvwrite.h` | newlib 1.10.0, unchanged |
| `newlib/stdio/fwalk.c` | newlib 1.10.0, unchanged |
| `newlib/stdio/local.h` | newlib 1.10.0, unchanged |
| `newlib/stdio/makebuf.c` | newlib 1.10.0, unchanged |
| `newlib/stdio/refill.c` | newlib 1.10.0, unchanged |
| `newlib/stdio/sprintf.c` | newlib 1.10.0, libc/stdio/sprintf.c (changed) |
| `newlib/stdio/sscanf.c` | newlib 1.8.2, libc/stdio/sscanf.c (changed) |
| `newlib/stdio/stdio.c` | newlib 1.10.0, libc/stdio/stdio.c (changed) |
| `newlib/stdio/ungetc.c` | newlib 1.10.0, unchanged |
| `newlib/stdio/vfscanf.c` | newlib 1.9.0, libc/stdio/vfscanf.c (changed) |
| `newlib/stdio/wsetup.c` | newlib 1.10.0, unchanged |

## University of California, Berkeley, the form with numbered conditions

**To keep.** The notice, the list of conditions and the disclaimer, in the source and in the documentation of a binary. Some of these files still have the condition of an acknowledgement in advertising; the text in the file counts.

| File | Origin |
|---|---|
| `data/newlib_ctype.c` | newlib, libc/ctype/ctype_.c (changed) |
| `newlib/stdio/vfiprintf.c` | newlib 1.9.0, libc/stdio/vfprintf.c (changed) |
| `newlib/stdio/vfprintf.c` | newlib 1.9.0, libc/stdio/vfprintf.c (changed) |
| `newlib/stdlib/qsort.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/strtol.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/strtoul.c` | newlib 1.10.0, unchanged |
| `newlib/string/strtok_r.c` | newlib 1.10.0, unchanged |

## Public domain (the malloc of Doug Lea, 2.6.4)

**To keep.** Nothing is asked. The comment which says so is kept. The changes made by newlib are under COPYING.NEWLIB.

| File | Origin |
|---|---|
| `newlib/include/mallocr.h` | newlib 1.10.0, libc/stdlib/mallocr.c (changed) |

## A. M. Kuchling (Python Cryptography Toolkit)

**To keep.** The notice: "Distribute and use freely; there are no restrictions on further dissemination and usage except those imposed by the laws of your country of residence."

| File | Origin |
|---|---|
| `scert/crypto/sha.c` | written from the executable with knowledge of the public file, see below |

## Cygnus Solutions (the string functions for the EE, by Jeff Johnston)

**To keep.** The notice: "Permission to use, copy, modify, and distribute this software is freely granted, provided that this notice is preserved."

| File | Origin |
|---|---|
| `newlib/string/memchr.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), unchanged |
| `newlib/string/memcmp.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), unchanged |
| `newlib/string/memcpy.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), changed as the file says |
| `newlib/string/memmove.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), changed as the file says |
| `newlib/string/memset.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), changed as the file says |
| `newlib/string/strcat.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), changed as the file says |
| `newlib/string/strcmp.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), unchanged |
| `newlib/string/strcpy.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), changed as the file says |
| `newlib/string/strlen.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), changed as the file says |
| `newlib/string/strncat.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), changed as the file says |
| `newlib/string/strncmp.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), unchanged |
| `newlib/string/strncpy.S` | newlib 1.10.0 for the PS2, libc/machine/r5900 (https://github.com/ps2dev/ps2toolchain, tag 2018-10-19, patches/newlib-1.10.0-PS2.patch), changed as the file says |

## zlib (Jean-loup Gailly and Mark Adler)

**To keep.** The notice in `src/zlib/zlib.h`: free for any use, also commercial, if the origin is not misrepresented, altered versions are marked as such, and the notice stays. The files are unaltered.

| File | Origin |
|---|---|
| `../src/zlib/*.c`, `*.h`, `README` | zlib 1.0 (January 27, 1996), unchanged: tag v0.99 of https://github.com/madler/zlib |

`src/zlib/include` is not part of zlib: a few declarations of the C library, written for this project.

## newlib, files without a notice of their own

**To keep.** newlib/COPYING.NEWLIB, which holds the notices of all contributors.

| File | Origin |
|---|---|
| `data/newlib_impure.c` | newlib, libc/reent/impure.c (changed) |
| `data/newlib_infinity.c` | newlib, libm/math/s_infconst.c (changed) |
| `newlib/ctype/tolower.c` | newlib 1.10.0, unchanged |
| `newlib/ctype/toupper.c` | newlib 1.10.0, unchanged |
| `newlib/errno/errno.c` | newlib 1.10.0, unchanged |
| `newlib/include/_ansi.h` | newlib 1.10.0, the headers |
| `newlib/include/_syslist.h` | newlib 1.10.0, the headers |
| `newlib/include/alloca.h` | newlib 1.10.0, the headers |
| `newlib/include/assert.h` | newlib 1.10.0, the headers |
| `newlib/include/ctype.h` | newlib 1.10.0, the headers |
| `newlib/include/errno.h` | newlib 1.10.0, the headers |
| `newlib/include/fcntl.h` | newlib 1.10.0, the headers |
| `newlib/include/float.h` | newlib 1.10.0, the headers |
| `newlib/include/ieeefp.h` | newlib 1.10.0, the headers |
| `newlib/include/locale.h` | newlib 1.10.0, the headers |
| `newlib/include/machine/ansi.h` | newlib 1.10.0, the headers |
| `newlib/include/machine/fastmath.h` | newlib 1.10.0, the headers |
| `newlib/include/machine/ieeefp.h` | newlib 1.10.0, the headers |
| `newlib/include/machine/setjmp-dj.h` | newlib 1.10.0, the headers |
| `newlib/include/machine/setjmp.h` | newlib 1.10.0, the headers |
| `newlib/include/machine/time.h` | newlib 1.10.0, the headers |
| `newlib/include/machine/types.h` | newlib 1.10.0, the headers |
| `newlib/include/malloc.h` | newlib 1.10.0, the headers |
| `newlib/include/math.h` | newlib 1.10.0, the headers |
| `newlib/include/reent.h` | newlib 1.10.0, the headers |
| `newlib/include/setjmp.h` | newlib 1.10.0, the headers |
| `newlib/include/signal.h` | newlib 1.10.0, the headers |
| `newlib/include/stdarg.h` | newlib 1.10.0, the headers |
| `newlib/include/stdlib.h` | newlib 1.10.0, the headers |
| `newlib/include/string.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/_types.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/config.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/errno.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/fcntl.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/features.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/param.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/reent.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/sched.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/signal.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/stat-dj.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/stat.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/time.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/types.h` | newlib 1.10.0, the headers |
| `newlib/include/sys/unistd.h` | newlib 1.10.0, the headers |
| `newlib/include/time.h` | newlib 1.10.0, the headers |
| `newlib/include/unistd.h` | newlib 1.10.0, the headers |
| `newlib/locale/locale.c` | newlib 1.10.0, libc/locale/locale.c (changed) |
| `newlib/math/s_isinf.c` | newlib 1.10.0, unchanged |
| `newlib/reent/closer.c` | newlib 1.10.0, unchanged |
| `newlib/reent/fstatr.c` | newlib 1.10.0, unchanged |
| `newlib/reent/killr.c` | newlib 1.10.0, libc/reent/signalr.c (changed) |
| `newlib/reent/lseekr.c` | newlib 1.10.0, unchanged |
| `newlib/reent/readr.c` | newlib 1.10.0, unchanged |
| `newlib/reent/sbrkr.c` | newlib 1.10.0, libc/reent/sbrkr.c (changed) |
| `newlib/reent/writer.c` | newlib 1.10.0, libc/reent/writer.c (changed) |
| `newlib/signal/signal.c` | newlib 1.10.0, unchanged |
| `newlib/stdio/fiprintf.c` | newlib 1.10.0, unchanged |
| `newlib/stdio/printf.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/abort.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/assert.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/atof.c` | newlib 1.10.0, libc/stdlib/atof.c (changed) |
| `newlib/stdlib/atoi.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/atol.c` | newlib 1.10.0, libc/stdlib/atol.c (changed) |
| `newlib/stdlib/calloc.c` | newlib 1.10.0, libc/stdlib/calloc.c (changed) |
| `newlib/stdlib/callocr.c` | newlib 1.10.0, libc/stdlib/mallocr.c (changed) |
| `newlib/stdlib/exit.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/freer.c` | newlib 1.10.0, libc/stdlib/mallocr.c (changed) |
| `newlib/stdlib/malloc.c` | newlib 1.10.0, libc/stdlib/malloc.c (changed) |
| `newlib/stdlib/mallocr.c` | newlib 1.10.0, libc/stdlib/mallocr.c (changed) |
| `newlib/stdlib/mbctype.h` | newlib 1.10.0, unchanged |
| `newlib/stdlib/mbtowc_r.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/rand.c` | newlib 1.10.0, unchanged |
| `newlib/stdlib/reallocr.c` | newlib 1.10.0, libc/stdlib/mallocr.c (changed) |
| `newlib/string/strcasecmp.c` | newlib 1.10.0, unchanged |
| `newlib/string/strcspn.c` | newlib 1.10.0, unchanged |
| `newlib/string/strings_portable.c` | written from the executable, after the generic string functions of newlib 1.10.0 |
| `newlib/string/strlwr.c` | newlib 1.10.0, unchanged |
| `newlib/string/strncasecmp.c` | newlib 1.10.0, unchanged |
| `newlib/string/strpbrk.c` | newlib 1.10.0, unchanged |
| `newlib/string/strstr.c` | newlib 1.10.0, unchanged |
| `newlib/string/strtok.c` | newlib 1.10.0, unchanged |
| `newlib/string/strupr.c` | newlib 1.10.0, unchanged |

## Particular cases

- **`scert/rt/mt19937.c`** (0x38cfd0 to 0x38d280). The function which makes the numbers, the seeding with 69069 and the variables are those of the version of the Mersenne Twister by Shawn Cokus (March 8, 1998).
  Its header was read in the copy at https://ftp.eso.org/scisoft/scisoft4/sources/ggobi/src/cokus.c: GNU Library General Public License, version 2 or later. The original place of the file no longer answers.
  Matsumoto's page of 1998 (https://www.math.sci.hiroshima-u.ac.jp/m-mat/MT/VERSIONS/C-LANG/ver980409.html) also quotes a letter of Cokus, "Feel free to do whatever you'd like with this implementation";
  the notice in the file is the stricter one and is followed here. Matsumoto's later versions have other seeding functions, so they cannot simply take its place.
- **`scert/crypto/sha.c`** (0x392110 to 0x394f08). The names of the fields, the order of the steps and the test of the byte order are those of A. M. Kuchling's sha.c, based on code which Peter Gutmann posted to sci.crypt.
  Read in the copy inside GNet 2.0.8. No statement by Gutmann himself was found.
- **`newlib/string/*.S`** (the 12 string functions). Copyright (C) 1999 by Cygnus Solutions; each file has the notice, which allows use, copying, changes and distribution as long as it is kept.
- **`runtime/throw.cpp`**. `#pragma exception_magic` and the shape of `__unexpected` were seen in the public mwcc-decomp (https://github.com/sozud/mwcc-decomp, src/runtime/ExceptionX86.cpp).
  That repository is dedicated to the public domain (CC0), but does not say where this file comes from: it is not confirmed that its CC0 covers the text. The rest was written from the executable.
- **ps2sdk** (https://github.com/ps2dev/ps2sdk, Academic Free License 2.0). Only names, parameters and types of system calls were compared with its headers (`include/syscalls.h` says so). No code comes from there.

## Not confirmed

- `scert/crypto/largeint.c`, `largeint_asm.c`, `prime.c`, `rsa.c`: the executable names `LargeInt.c` and `RSA.c`, but holds no notice, and no public origin was looked for beyond that. The same for the cipher in `rc4.c`, a variant of RC4.
- These files of GCC hold no notice of their own: `libgcc/gcc-a/defaults.h`, `libgcc/gcc-a/machmode.h`, `libgcc/gcc-a/tconfig.h`, `libgcc/gcc-b/defaults.h`, `libgcc/gcc-b/machmode.h`, `libgcc/gcc-b/tconfig.h`, `libgcc/gcc-b/tsystem.h`, `libgcc/units4/tconfig.h`. They come with files under the GPL.
- `include/gcc`: small versions of headers of the compiler. The files themselves hold no notice; `stddef.h`, `stdarg.h` and `va-mips.h` follow those of GCC.
- `runtime`: written from the executable. The original belongs to Metrowerks; `libkernl`, `libgraph`, `libdma`, `libdev`, `libvu0`, `libmpeg`, `libipu`, `libcdvd`, `libpad`, `libmtap`, `libmc`, `libmrpc`, `scert`, `libeznet` and `medius` are written from the executable too.
  The originals belong to their owners, and no licence for them is claimed here.
