CC := clang-18
CXX := clang++-18
export CC CXX

.PHONY: lama tooling examples clean-examples
.PHONY: bytecode-dumper configure-bytecode-dumper lama-virtual-machine configure-lama-virtual-machine
.PHONY: test-lama-virtual-machine

lama:
	cd Lama && GNUMAKEFLAGS="CC=$(CC)" opam exec -- dune build --profile=release @install
	cd Lama && opam exec -- dune install --profile=release

# -B ensures Bear records commands even when objects are up to date.
tooling: configure-bytecode-dumper configure-lama-virtual-machine
	mkdir -p build/lama
	bear --output build/lama/compile_commands.json -- $(MAKE) -B -C Lama/virtual_machine CC=$(CC) BUILD_DIR=$(CURDIR)/build/lama/vm TARGET=$(CURDIR)/build/lama/lamavm

configure-bytecode-dumper:
	cmake --preset clang18 -S bytecode-dumper -DCMAKE_C_COMPILER=$(CC) -DCMAKE_CXX_COMPILER=$(CXX)

bytecode-dumper: configure-bytecode-dumper
	cmake --build build/clang18/bytecode-dumper

configure-lama-virtual-machine:
	cmake --preset clang18 -S lama-virtual-machine -DCMAKE_C_COMPILER=$(CC) -DCMAKE_CXX_COMPILER=$(CXX)

lama-virtual-machine: configure-lama-virtual-machine
	cmake --build build/clang18/lama-virtual-machine

test-lama-virtual-machine: lama-virtual-machine
	ctest --test-dir build/clang18/lama-virtual-machine --output-on-failure --no-tests=error

examples:
	+./examples/dump-bytecode.sh

clean-examples:
	rm -f examples/*/*.bc examples/*/*.i examples/*/*.dump.txt
