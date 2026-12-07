  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/mutual-recursion/Parity.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Parity:9': code at 0x0000002a: unsupported instruction DROP
