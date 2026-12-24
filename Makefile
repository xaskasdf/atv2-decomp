# make: compile, link and compare every function, then build the executable and check its hash
OBJ := build/obj
SHA := 11b80faea827c5550df607d24c8c4f38a9e44cf55e3ecac9e1daeb3aca9d7c49

all: image

check-setup:
	@python3 tools/check_setup.py

compile: check-setup
	mkdir -p $(OBJ)
	OUT_DIR=$(OBJ) python3 tools/curated_baseline.py

link: compile
	python3 tools/relink.py check $(OBJ)

image: link
	python3 tools/relink.py image $(OBJ) build/SCUS_972.11 --strict --save-map
	python3 tools/check_all.py
	echo "$(SHA)  build/SCUS_972.11" | sha256sum -c

# only some units: make unit U="Icon Water"
unit: check-setup
	@python3 tools/unit.py $(U)

clean:
	rm -rf build

.PHONY: all check-setup compile link image unit clean
