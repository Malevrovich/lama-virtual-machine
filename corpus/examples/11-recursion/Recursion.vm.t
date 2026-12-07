  $ "$LAMA_VM" "$BYTECODE_DIR/examples/11-recursion/Recursion.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Recursion:2': code at 0x00000056: unsupported instruction LD_ARG
