  $ "$LAMA_VM" "$BYTECODE_DIR/examples/16-pattern-matching/PatternMatching.bc" 2>stderr
  [1]
  $ cat stderr
  module 'PatternMatching:9': code at 0x0000001d: unsupported instruction SEXP
