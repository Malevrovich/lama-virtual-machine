  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/mutual-recursion/Parity.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Parity:6': code at 0x00000056: unsupported instruction LD_ARG
