  $ "$LAMA_VM" "$BYTECODE_DIR/examples/11-recursion/Recursion.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Recursion:9': code at 0x0000002a: unsupported instruction DROP
