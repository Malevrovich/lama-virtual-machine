  $ "$LAMA_VM" "$BYTECODE_DIR/examples/20-list/ListPattern.bc" 2>stderr
  [1]
  $ cat stderr
  At ListPattern.bc 0x00000018, in ListPattern.__entry_point
  Translation error: unsupported instruction SEXP
