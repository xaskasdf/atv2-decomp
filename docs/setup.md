# Setting up from scratch

You need three things that are not in this repository: the game's executable, the compiler and wibo. Everything else is
Python's standard library. The build is tested on Ubuntu under WSL 2 (x86-64) with Python 3.12. It has not been tested on
macOS or with Windows Python.

## 1. A Linux shell

On Windows, open PowerShell as administrator, run `wsl --install`, restart, and open Ubuntu. Then, in Ubuntu or on any
Debian-like system:

```sh
sudo apt update
sudo apt install -y git make python3 curl
git clone https://github.com/xaskasdf/atv2-decomp.git
cd atv2-decomp
```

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

## 3. The compiler

The game was built with Metrowerks CodeWarrior for PlayStation 2. You need `mwccps2.exe` from version 3.0.3, build 020716.
It is commercial software, so it is not included here and you have to supply your copy.

```sh
mkdir -p compiler/mwcps2-3.0.3-020716
cp /mnt/c/path/to/mwccps2.exe compiler/mwcps2-3.0.3-020716/
```

Only that file is used. Other builds of the compiler give different code.

## 4. wibo

[wibo](https://github.com/decompals/wibo) runs the Windows compiler without Wine. The build looks for it at `~/bin/wibo`:

```sh
mkdir -p ~/bin
curl -L -o ~/bin/wibo https://github.com/decompals/wibo/releases/download/1.3.0/wibo-x86_64
chmod +x ~/bin/wibo
```

To keep it elsewhere, set `WIBO` to its path: `export WIBO=/path/to/wibo`.

## 5. Check and build

```sh
make check-setup
make
```

`make check-setup` compares the executable and the compiler with their expected hashes and says which is wrong:

| File | SHA-256 |
| --- | --- |
| `config/SCUS_972.11` | `11b80faea827c5550df607d24c8c4f38a9e44cf55e3ecac9e1daeb3aca9d7c49` |
| `mwccps2.exe` | `c894c769efbce7938f7c334ee408e6e3c1fae2da033e02cbdecfe9f88210f236` |

`make` takes a couple of minutes. A good build ends like this, and the executable is `build/SCUS_972.11`:

```text
6954 functions, 0 problems
build/SCUS_972.11: OK
```

## Changing a function

Each function starts with a comment that gives its address and size, `/* 0x003444a0 (544 B) ...`. The tools find functions by
it, so keep it right above the function. To find one by name or address, search `config/curated_baseline.csv`, which also
names its unit. A unit is a file in `src/curated`.

After an edit, compile and compare that unit alone, which takes about ten seconds:

```sh
make unit U=Icon
```

It lists each function that no longer matches, or prints `0 differ`. If you change a header, run the whole `make`: other
units include it. A new `.cpp` file also has to be added to `config/units.txt`. After renaming a function, run the whole
`make` before `make unit`.

`make` rewrites the result tables in `config`. With everything matching they stay the same, so `git status` shows nothing.

## The check on GitHub

Every push and pull request runs `python3 tools/check_repo.py`: no binaries or private paths, valid Python, and a complete
unit list. You can run it too; it needs nothing extra.

Pushes to this repository also build the whole executable and compare its hash, with `tools/link_map.py`. It does not use
the original executable. It needs only the compiler and `build/externals.bin`, the 472 KB of libraries and data that have no
source yet, which are kept in a private repository. Pull requests from forks do not get them, so a maintainer runs the full
check after reading the change.

`make` writes `config/link_map.json`, which says where the linker puts each unit's data. If it changes, commit it with your
change. If `build/externals.bin` changes too (its hash is in that file), a maintainer has to update the private copy.

## When something fails

| Message | What to do |
| --- | --- |
| `BAD ... missing` | Put the file at the path shown. |
| `BAD ... a different file` | It is another version of the game or the compiler. |
| `BAD ... does not run here` | Use the `wibo-x86_64` download on x86-64 Linux, and `chmod +x` it. |
| `compile errors in: ...` | The compiler's messages are in `build/obj/errors.txt`. |
| `N functions, M problems` | Those functions differ from the original; the list says which. |
| `Usage Warning ... 'MWCIncludes' not found` | Harmless. |

The hash alone does not prove a complete build: the linker fills anything missing with the original's bytes. That is why
`make` also requires every function to be compiled and identical.
