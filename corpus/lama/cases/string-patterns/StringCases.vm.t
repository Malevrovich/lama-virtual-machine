  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/string-patterns/StringCases.bc" 2>stderr
  [1]
  $ cat stderr
  At StringCases.bc 0x00000013, in StringCases.__entry_point
  Translation error: unsupported instruction STRING
