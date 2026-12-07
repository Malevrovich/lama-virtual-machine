# Lama's Dune rule invokes make TARGET=lama.exe with no explicit goal.
ifeq ($(origin TARGET):$(TARGET),command line:lama.exe)
lama_vm_adapter := $(dir $(lastword $(MAKEFILE_LIST)))upstream_vm.sh
.DEFAULT_GOAL := use-project-vm

.PHONY: use-project-vm
use-project-vm:
	ln -s -- "$(lama_vm_adapter)" "$(TARGET)"
endif
