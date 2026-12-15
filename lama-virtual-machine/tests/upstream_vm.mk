# Lama's Dune rule invokes make TARGET=lama.exe with no explicit goal.
ifeq ($(origin TARGET):$(TARGET),command line:lama.exe)
.DEFAULT_GOAL := use-project-vm

.PHONY: use-project-vm
use-project-vm:
	ln -s -- "$(LAMA_VM)" "$(TARGET)"
endif
