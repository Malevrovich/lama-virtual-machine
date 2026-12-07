  $ "$LAMA_VM" "$BYTECODE_DIR/examples/15-sexp/SExpression.bc" 2>stderr
  [1]
  $ cat stderr
  module 'SExpression': code at 0x00000013: unsupported instruction SEXP
