  $ "$LAMA_VM" "$BYTECODE_DIR/examples/15-sexp/SExpression.bc" 2>stderr
  [1]
  $ cat stderr
  At SExpression.bc 0x00000013, in SExpression.__entry_point
  Translation error: unsupported instruction SEXP
