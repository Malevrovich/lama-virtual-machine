  $ "$LAMA_VM" "$BYTECODE_DIR/examples/02-arithmetic/Arithmetic.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Arithmetic:1': code at 0x00000018: unsupported instruction ADD
