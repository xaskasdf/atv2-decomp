# make: compile, link and compare every function, then build the executable and check its hash
all: image

# the GCC builds for the libraries, from their public releases
compilers:
	sh tools/get_compilers.sh

check-setup:
	@python3 tools/derive_compiler.py
	@python3 tools/check_setup.py

# make KEY=generated, or KEY=FILE: with another RSA key, so not the original's bytes (docs/rsa_key.md)
KEY ?=
export KEY

image: check-setup
	@python3 tools/build_all.py $(if $(KEY),build/own_key/,build/)SCUS_972.11

# write the original's key from your copy of the game, once
key:
	@python3 tools/rsa_key.py extract config/SCUS_972.11

elf: image

# only some units, or files of the libraries: make unit U="Icon Water", make unit U=libpad/libpad.c
unit: check-setup
	@python3 tools/unit.py $(U)

clean:
	rm -rf build

.PHONY: all key compilers check-setup image elf unit clean
