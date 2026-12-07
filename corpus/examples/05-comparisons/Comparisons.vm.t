  $ "$LAMA_VM" "$BYTECODE_DIR/examples/05-comparisons/Comparisons.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Comparisons:1': code at 0x00000018: unsupported instruction LT
