  $ "$LAMA_VM" "$BYTECODE_DIR/bytecode/string-table-suffix.bc" 2>stderr
  [1]
  $ cat stderr
  module 'string-table-suffix': code at 0x00000009: unsupported instruction STRING
