  $ "$LAMA_VM" "$BYTECODE_DIR/examples/16-pattern-matching/PatternMatching.bc" 2>stderr
  [1]
  $ cat stderr
  At PatternMatching.bc 0x0000001d, in PatternMatching.__entry_point
  Translation error: unsupported instruction SEXP
