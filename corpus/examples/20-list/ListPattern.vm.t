  $ "$LAMA_VM" "$BYTECODE_DIR/examples/20-list/ListPattern.bc" 2>stderr
  [1]
  $ cat stderr
  module 'ListPattern': code at 0x00000018: unsupported instruction SEXP
