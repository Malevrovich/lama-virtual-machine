  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/variadic-printf/IndirectPrintf.bc" 2>stderr
  zero
  one 7
  two 3
  $ cat stderr
