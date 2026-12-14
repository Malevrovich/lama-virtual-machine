  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/nested-patterns/Unpack.bc" 2>stderr
  [1]
  $ cat stderr
  At Unpack.bc 0x00000022, in Unpack.__entry_point
  Translation error: unsupported instruction SEXP
