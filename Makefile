# open-bn. Most targets run inside the open-bn-env Docker image (make env).
#
# Variables passed into the container:
#   UNITS=<file>             check only the units listed in <file> (same format as config/units.txt)
#   VERBOSE=1                print the detailed statistics of each step
#   RELINK_ALLOW_STALE=1, RELINK_ALLOW_MISSING=1   let `make link` run with stale objects or missing symbols
#   VARIANT=<name>           `make link` / `make link-cmp` build and check a variant of config/variants.txt
#   BN_TARGET=<name>         work on a module of config/modules.txt or a program of config/programs.txt
#                            instead of bn (tools/target.py, docs/modules.md, docs/programs.md): split,
#                            symtab, check, link and link-cmp
DOCKER_ENV = $(if $(BN_TARGET),-e BN_TARGET="$(BN_TARGET)") $(if $(UNITS),-e UNITS="$(UNITS)") $(if $(VERBOSE),-e VERBOSE="$(VERBOSE)") \
    $(if $(VARIANT),-e VARIANT="$(VARIANT)") \
    $(if $(RELINK_ALLOW_STALE),-e RELINK_ALLOW_STALE="$(RELINK_ALLOW_STALE)") $(if $(RELINK_ALLOW_MISSING),-e RELINK_ALLOW_MISSING="$(RELINK_ALLOW_MISSING)")
# Run as the host user so that files written under build/ are not owned by root.
DOCKER_USER = --user $(shell id -u):$(shell id -g) -e HOME=/tmp
DOCKER = docker run --rm --platform linux/amd64 $(DOCKER_USER) $(DOCKER_ENV) -v "$(PWD):/work" open-bn-env

# A module of config/modules.txt or a program of config/programs.txt (BN_TARGET), or empty for bn.
TARGET = $(filter-out bn,$(BN_TARGET))
# One path or attribute of that target (tools/target.py --get): elf, asm, build, kind, ...
tget = $(shell BN_TARGET=$(TARGET) python3 tools/target.py --get $(1))
# An unknown BN_TARGET stops here (target.py prints why): tget would give empty paths.
ifneq ($(TARGET),)
ifeq ($(call tget,kind),)
$(error BN_TARGET=$(TARGET) is not a target)
endif
endif

# The reference disassembly (make split) is missing on a fresh clone: check runs split first.
NEED_SPLIT = $(if $(and $(wildcard expected/asm/*.s),$(wildcard expected/functions.txt),$(wildcard build/dnas/bn-jpn.dec.elf)),,1)

.PHONY: check check-bn check-target format link link-bn link-target link-in link-cmp \
        env venv need-buildx sony-gcc sony-gcc-kit sony-binutils small sdk-gcc kit headers bootstrap \
        split decrypt got-debt modules symtab scripts

## Build and verify

# Check the formatting of src/, compile every unit and compare functions, data and exception tables with the original;
# for bn also the encrypted stages of Chloe (docs/dnas.md) and the scripts (docs/scripts.md).
check: $(if $(TARGET),check-target,check-bn)

# A module or a program (BN_TARGET=<name>): functions, data and exception tables (docs/modules.md,
# docs/programs.md).
check-target:
	@[ -f $(call tget,elf) ] || { echo "error: $(call tget,elf) missing: run make modules" >&2; exit 2; }
	@$(if $(wildcard $(call tget,asm)/*.s),,$(MAKE) --no-print-directory split)
	@$(DOCKER) python3 tools/format.py --check
	@python3 tools/check_toolchain.py
	@python3 tools/statics.py --verify-list
	@python3 tools/extract_assets.py
	@$(DOCKER) python3 tools/vuasm.py
	@$(DOCKER) python3 tools/check.py
	@$(DOCKER) python3 tools/datacheck.py
	@$(DOCKER) python3 tools/ehcheck.py

check-bn:
	@[ -f orig/bn-jpn.elf ] || { echo "error: orig/bn-jpn.elf missing (see Building in README.md)" >&2; exit 2; }
	@$(if $(NEED_SPLIT),$(MAKE) --no-print-directory split)
	@$(DOCKER) python3 tools/format.py --check
	@python3 tools/check_toolchain.py
	@python3 tools/statics.py --verify-list
	@python3 tools/extract_assets.py
	@$(DOCKER) python3 tools/vuasm.py
	@$(DOCKER) python3 tools/check.py
	@$(DOCKER) python3 tools/datacheck.py
	@$(DOCKER) python3 tools/ehcheck.py
	@$(if $(UNITS),true,$(DOCKER) python3 tools/chloe.py)
	@$(if $(UNITS),true,$(DOCKER) python3 tools/scriptcheck.py)

# The scripts alone (src/bnx/ and src/channels/): ARGS=<path> for some, ARGS=channels/<channel> for a channel, ARGS=-v
# for one line each.
scripts:
	@$(DOCKER) python3 tools/scriptcheck.py $(ARGS)

# Format src/ with the pinned clang-format (tools/format.py); check verifies it first.
format:
	@$(DOCKER) python3 tools/format.py

# Link build/relink/bn.elf (a module: build/modules/<name>/<name>.so, a program:
# build/programs/<name>/<name>) from the objects of the
# last full `make check`. fetch.py runs on the host because it needs the network (it downloads
# the third-party libraries the link needs into build/relink/dl/); the rest runs in the container.
link: $(if $(TARGET),link-target,link-bn)

link-target:
	@for f in check.json datacheck.json ehcheck.json; do \
		[ -f $(call tget,build)/$$f ] || { echo "error: $(call tget,build)/$$f missing: run a full BN_TARGET=$(TARGET) make check first" >&2; exit 2; }; \
	done
	@python3 tools/relink/fetch.py
	@$(DOCKER) sh tools/relink/link_$(if $(filter programs,$(call tget,kind)),program,module).sh

link-bn:
	@for f in build/check.json build/datacheck.json build/ehcheck.json; do \
		[ -f $$f ] || { echo "error: $$f missing: run a full make check first" >&2; exit 2; }; \
	done
	@mkdir -p build/relink
	@python3 tools/relink/fetch.py
	@$(DOCKER) make --no-print-directory link-in

link-in:
	@[ -f /.dockerenv ] || { echo "error: link-in runs only in the container, use make link" >&2; exit 2; }
	@python3 -c 'import elftools' 2>/dev/null || { echo "error: open-bn-env has no pyelftools, rebuild it with make env" >&2; exit 2; }
	@[ build/layoutcheck.json -nt build/check.json ] || python3 tools/layoutcheck.py > build/relink/layoutcheck.log
	@python3 tools/relink/make_libs.py > build/relink/make_libs.log
	@python3 tools/relink/link_order.py > build/relink/link_order.log
	@python3 tools/relink/make_blobs.py > build/relink/make_blobs.log
	@sh tools/relink/link.sh 2> build/relink/link.log; st=$$?; cat build/relink/link.log >&2; exit $$st

# Compare build/relink/bn.elf (a module or a program: its linked file) with the original
# (exit 1 if the SHA1 differs).
link-cmp:
	@$(if $(TARGET),,[ -f build/relink/bn.elf ] || { echo "error: build/relink/bn.elf missing: run a full make check, then make link" >&2; exit 2; })
	@$(DOCKER) sh tools/relink/link_cmp.sh

## Toolchain setup

# Everything a new machine needs: the Docker image, Sony gcc and binutils, the Small compilers, the PS2 SDK compilers,
# the PS2 Linux Kit headers.
bootstrap: need-buildx env sony-gcc sony-gcc-kit sony-binutils small sdk-gcc kit headers
	@echo "bootstrap  done; test it with: tools/match adler32 ref/zlib-1.1.3/adler32.c"

env:
	cd docker && docker build --platform linux/amd64 -t open-bn-env .

# Host-side tools in .venv (gitignored): the pinned clang-format, used by tools/format.py on the host
# (pre-commit hook, editor). The version comes from tools/format.py.
venv:
	@[ -x .venv/bin/python ] || python3 -m venv .venv
	@.venv/bin/pip install -q --disable-pip-version-check clang-format==$$(python3 tools/format.py --version)
	@echo "venv       $$(.venv/bin/clang-format --version)"

# docker build --output (sony-gcc, sony-gcc-kit, sony-binutils, small) needs BuildKit: the buildx plugin.
need-buildx:
	@docker buildx version >/dev/null 2>&1 || { echo "error: docker buildx not found; install it (Ubuntu/Mint: sudo apt install docker-buildx)" >&2; exit 2; }

sony-gcc: need-buildx
	cd docker && docker build --platform linux/amd64 -f Dockerfile.sonygcc --output=toolchain/sony .

# The same compiler without the exception_receiver patch, for bn_asap (docs/compiler.md).
sony-gcc-kit: need-buildx
	cd docker && docker build --platform linux/amd64 -f Dockerfile.sonygcc --build-arg EXCEPTION_RECEIVER=0 --output=toolchain/sony-kit .

sony-binutils: need-buildx
	cd docker && docker build --platform linux/amd64 -f Dockerfile.sonybinutils --output=toolchain/sonybinutils .

# The Small compilers of the scripts (docker/small/README.md) into docker/toolchain/small/: sc, sc4 and sc18.
small: need-buildx
	cd docker && docker build --platform linux/amd64 -f Dockerfile.small --output=toolchain/small .

# The compilers of the PS2 SDK, for stage 2 of Chloe (docs/compiler.md), into docker/toolchain/sdk/.
sdk-gcc:
	@python3 tools/fetch_sdk_gcc.py

# glibc and kernel headers from the PS2 Linux Kit disc 2 (archive.org) into docker/kit/rootfs.
kit:
	@python3 tools/fetch_kit.py

headers:
	@$(DOCKER) sh tools/setup_cxx_headers.sh

## Steps used by check

# Reference disassembly of every function into expected/asm/ (a module or a program:
# expected/modules/<name>/asm/ or expected/programs/<name>/asm/). Decrypts the DNAS code first, in bn and in the
# modules that have some.
split: $(if $(TARGET),$(if $(wildcard $(call tget,config)/dnas2_regions.txt),decrypt),decrypt)
	@$(DOCKER) python3 tools/split.py

# Extract the original modules (config/modules.txt) into orig/modules/ and the programs (config/programs.txt)
# into orig/programs/; MODULES="top pfsd ..." for some only.
modules:
	@python3 tools/fetch_modules.py $(MODULES)

# Regenerate the symbol list and the unnamed functions of a module or a program from its original.
symtab:
	@[ -n "$(TARGET)" ] || { echo "error: symtab is for modules and programs: BN_TARGET=<name> make symtab" >&2; exit 2; }
	@python3 tools/symtab.py $(TARGET) --write
	@BN_TARGET=$(TARGET) python3 tools/statics.py --write | tail -1

# Decrypt the DNAS-protected code into build/dnas/ (a module: build/modules/<name>/dnas/) and verify the protection
# pattern. DNAS1 is only in bn.
decrypt:
	@for t in dnas2_decrypt $(if $(TARGET),,dnas1_decrypt); do \
		out=$$(python3 tools/$$t.py) || { echo "$$out" | tail -5; echo "error: tools/$$t.py failed"; exit 1; }; \
		echo "$$out"; \
	done
	@$(DOCKER) python3 tools/dnas_ref.py --verify

# Update the symbol identity debt files in config/ after a full check (ARGS=--add to add lines).
got-debt:
	@$(DOCKER) python3 tools/gotident.py --write-debt $(ARGS)
