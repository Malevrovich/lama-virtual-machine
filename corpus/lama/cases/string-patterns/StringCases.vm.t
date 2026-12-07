  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/string-patterns/StringCases.bc" 2>stderr
  [1]
  $ cat stderr
  module 'StringCases:9': code at 0x00000013: unsupported instruction STRING
