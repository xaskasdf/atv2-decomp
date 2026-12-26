# Setting up from scratch

You need five things that are not in this repository: the game's executable, an RSA key which a command takes out of it, the
game's compiler, wibo, and the GCC builds for the libraries, which a script downloads. Everything else is Python's standard library. The build is tested on Ubuntu under WSL 2 (x86-64) with Python 3.12. It has not been tested on
macOS or with Windows Python.

## 1. A Linux shell

On Windows, open PowerShell as administrator, run `wsl --install`, restart, and open Ubuntu. Then, in Ubuntu or on any
Debian-like system:

```sh
sudo apt update
sudo apt install -y git make g++ python3 curl xz-utils libc6-i386
git clone https://github.com/xaskasdf/atv2-decomp.git
cd atv2-decomp
```

`libc6-i386` lets a 64-bit system run the GCC builds, which are 32-bit programs.

Under WSL, clone inside the Linux home folder (`~`), not under `/mnt/c`, where many small files are slow. Run the rest of
the commands from the `atv2-decomp` folder.

## 2. The game's executable

You need `SCUS_972.11` from your own NTSC-U disc of *ATV Offroad Fury 2*. It is a plain file in the root folder of the disc:
open the disc, or an image you made of it, with your file manager or 7-Zip and copy it out. From WSL, Windows drives are
under `/mnt`:

```sh
cp /mnt/c/path/to/SCUS_972.11 config/
```

It is 3,543,492 bytes. Other regions and revisions do not work: every address in the project belongs to this file.

The executable carries an RSA key with its private half. The key file is absent from the source tree.
Write it to `inputs/rsa_key.bin`, which git ignores:

```sh
make key
```

[rsa_key.md](rsa_key.md) says what it is for, and how to build with a key of your own instead.

## 3. The game's compilers

The game was built with Metrowerks CodeWarrior for PlayStation 2. You need `mwccps2.exe` from version 3.0.3, build 020716,
and for zlib, which is linked in the game, `mwccmips.exe` from version 2.3, build 991202. They are commercial software, so
they are not included or downloaded here and you have to supply your copies.

```sh
mkdir -p compiler/mwcps2-3.0.3-020716 compiler/mwcps2-2.3-991202
cp /mnt/c/path/to/mwccps2.exe compiler/mwcps2-3.0.3-020716/
cp /mnt/c/path/to/mwccmips.exe compiler/mwcps2-2.3-991202/
```

Only those files are used. Other builds of the compiler give different code.

For the four files of the C++ runtime library, `make` derives another compiler from yours: `tools/derive_compiler.py`
changes one limit in a copy, and its comment says which and why. In the same way it makes the compiler for zlib, from
2.3. No released build is known to give that code. All files are checked by their hash, and
the README counts these functions apart.

## 4. wibo

[wibo](https://github.com/decompals/wibo) runs the Windows compiler without Wine. The build looks for it at `~/bin/wibo`:

```sh
mkdir -p ~/bin
curl -L -o ~/bin/wibo https://github.com/decompals/wibo/releases/download/1.3.0/wibo-x86_64
chmod +x ~/bin/wibo
```

To keep it elsewhere, set `WIBO` to its path: `export WIBO=/path/to/wibo`.

## 5. The compilers of the libraries

```sh
make compilers
```

This downloads three builds of GCC for the console (2.96, 2.9-991111 and 2.9-991111-01, 44 MB unpacked) from the public
releases of [decompme/compilers](https://github.com/decompme/compilers/releases/tag/compilers) into `compiler/`, and checks
their SHA-256. `compiler/` is ignored by git: do not add compilers to the repository.

## 6. Check and build

```sh
make check-setup
make
make KEY=generated     # or: a build with an RSA key of your own, not identical to the original
```

`make check-setup` compares the executable and the compilers with their expected hashes and says which is wrong. Yours are:

| File | SHA-256 |
| --- | --- |
| `config/SCUS_972.11` | `11b80faea827c5550df607d24c8c4f38a9e44cf55e3ecac9e1daeb3aca9d7c49` |
| `mwccps2.exe` | `c894c769efbce7938f7c334ee408e6e3c1fae2da033e02cbdecfe9f88210f236` |
| `mwccmips.exe` | `cb17a8aaa62dd423c6d8aeced465446b3802d523e36b3e9259aaab0727e3a9e7` |

`make` takes a couple of minutes the first time. Objects and what was found about them are kept in `build/cache`, so later
only what changed is done again: a quarter of a minute when nothing did, a minute after most changes.
It uses all processors; `make JOBS=4` uses four. A good build ends like this, and the executable is `build/SCUS_972.11`:

```text
game: 6955 functions; libraries: 2111 functions, ...; 0 bytes copied from the original; 0 problems
build/SCUS_972.11: SHA-256 11b80faea827..., the original's; all of it from source
```

`all of it from source` means that no byte was copied from the original: where a function differs, or something has no source,
the tools copy it, say so and fail. They also stop when a unit has no object or an old one.

## Changing a function

Each function starts with a comment that gives its address and size, `/* 0x003444a0 (544 B) ...`. The tools find functions by
it, so keep it right above the function. To find one by name or address, search `config/curated_baseline.csv`, which also
names its unit. A unit is a file in `src/curated`. The ten units of zlib are in `src/zlib`: they are the published files, not to
be edited, and `config/zlib.csv` has their addresses.

After an edit, compile and compare that unit alone, which takes about ten seconds:

```sh
make unit U=Icon
```

It lists each function that no longer matches, or prints `0 differ`. If you change a header, run the whole `make`: other
units include it. A new `.cpp` file also has to be added to `config/units.txt`. After renaming a function, run the whole
`make` before `make unit`.

The libraries are in `sdk/`, and work the same way with the path of the file:

```sh
make unit U=libpad/libpad.c
python3 tools/sdk_link.py why 0x377580    # the words of a function which differ
```

There the first line of a file gives its compiler and flags, and must agree with `sdk/files.csv`, the list the build goes
by. A new file or function has to be added to that list. The comment behind a declaration (`extern int g_x; /* 0x00460e20 */`)
gives a variable's address. `config/sdk_open.txt` can list
functions which are known not to be identical; it is empty.

`make` rewrites the figures in the README and the result tables in `config`. With everything
matching they stay the same, so `git status` shows nothing.

## The check on GitHub

Every push and pull request runs `python3 tools/check_repo.py`: no binaries, private paths or raw
machine code, valid Python, complete lists of files, and the README's figures. You can run it too; it needs nothing extra.
With the game in `config` it also looks for arrays which are the original's code.

Pushes to this repository also build the whole executable and compare its hash, with `tools/link_map.py`; then once more
with a new RSA key, where only the key may differ. This does not use the original executable. It downloads the GCC builds,
and needs only the two Metrowerks compilers and `rsa_key.bin`, which are kept in a private repository; each file there has
its line in `SHA256SUMS`. Pull requests from forks do not get them, so a maintainer runs the full check after reading the
change.

`make` writes `config/link_map.json` and `config/sdk_map.json`, which say where the linker puts each unit's data. If they
change, commit them with your change.

## Publishing a release

Pushing a new version tag such as `v1.0.0` to `xaskasdf/atv2-decomp` runs the [release workflow](../.github/workflows/release.yml).
It runs the same checks and builds, then publishes only `SCUS_972.11` and `own_key.elf`. Both files contain their
[RSA keys](rsa_key.md), including the private parts. Ordinary pushes, pull requests and manual checks publish nothing.

The workflow uses the existing `BUILD_INPUTS_KEY` secret for the private inputs. Only the publishing job gets write
access to the repository. It records the source commit, the workflow run and both SHA-256 hashes in the notes of a new
release. It adds missing files and keeps existing ones, including the key generated for that release.

If the build succeeded but publishing failed, open **Actions → release → Run workflow** on `main` and enter the
original tag. The equivalent command for `v1.0.0` is `gh workflow run release.yml --ref main -f tag=v1.0.0`.
This runs the current publishing code with the two verified files from the original tag build. It checks that the
tag still points to the same commit. The files are available for one day. A manual retry does not rebuild them,
generate another key or move the tag.

## When something fails

| Message | What to do |
| --- | --- |
| `BAD ... missing` | Put the file at the path shown. |
| `BAD ... a different file` | It is another version of the game or the compiler. |
| `BAD  RSA key ... missing` | `make key` |
| `BAD ... it is a 32-bit program` | `sudo apt install libc6-i386` |
| `BAD ... does not run here` | Use the `wibo-x86_64` download on x86-64 Linux, and `chmod +x` it. |
| `compile errors in: ...` | The compiler's messages are in `build/obj/errors.txt`. |
| `... M problems` | Those functions differ from the original; the list says which. |
| `Usage Warning ... 'MWCIncludes' not found` | Harmless. |

The hash alone does not prove a complete build: the linker fills anything missing with the original's bytes. That is why
`make` also requires every function to be compiled and identical, but for those of `config/sdk_open.txt`.
