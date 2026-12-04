CC := clang-18
export CC

BUILD_DIR ?= build
PRESET ?= clang18
LAMA_RUNTIME_SOURCE_DIR ?= $(CURDIR)/Lama/runtime
LAMA_RUNTIME_ARCHIVE ?=

ifneq ($(words $(abspath $(BUILD_DIR))),1)
$(error BUILD_DIR must be a non-empty path without spaces)
endif

preset_build_dir := $(abspath $(BUILD_DIR))/$(PRESET)
vm_build_dir := $(preset_build_dir)/lama-virtual-machine
dumper_build_dir := $(preset_build_dir)/bytecode-dumper
cmake_testing := $(if $(filter test test-lama-virtual-machine,$(MAKECMDGOALS)),-DBUILD_TESTING=ON)

.PHONY: lama lama-runtime tooling
.PHONY: bytecode-dumper configure-bytecode-dumper lama-virtual-machine configure-lama-virtual-machine
.PHONY: test test-lama-virtual-machine update-goldens

lama:
	cd Lama && GNUMAKEFLAGS="CC=$(CC)" opam exec -- dune build --profile=release @install
	cd Lama && opam exec -- dune install --profile=release

lama-runtime: configure-lama-virtual-machine
	cmake --build "$(vm_build_dir)" --target lama-runtime-archive

# Bear needs a full rebuild to record all compile commands.
tooling:
	$(MAKE) configure-bytecode-dumper configure-lama-virtual-machine BUILD_DIR=build PRESET=clang18
	mkdir -p build/lama
	bear --output build/lama/compile_commands.json -- $(MAKE) -B -C Lama/virtual_machine \
		"CC=$(CC)" BUILD_DIR="$(CURDIR)/build/lama/vm" TARGET="$(CURDIR)/build/lama/lamavm"

configure-bytecode-dumper:
	cmake --preset "$(PRESET)" -S bytecode-dumper -B "$(dumper_build_dir)"

bytecode-dumper: configure-bytecode-dumper
	cmake --build "$(dumper_build_dir)"

configure-lama-virtual-machine:
	cmake --preset "$(PRESET)" -S lama-virtual-machine -B "$(vm_build_dir)" $(cmake_testing) \
		-DLAMA_RUNTIME_ARCHIVE="$(LAMA_RUNTIME_ARCHIVE)" -DLAMA_RUNTIME_SOURCE_DIR="$(LAMA_RUNTIME_SOURCE_DIR)"

lama-virtual-machine: configure-lama-virtual-machine
	cmake --build "$(vm_build_dir)"

test test-lama-virtual-machine: lama-virtual-machine
	ctest --test-dir "$(vm_build_dir)" --output-on-failure --no-tests=error

update-goldens:
	cmake --build "$(vm_build_dir)" --target update-goldens
