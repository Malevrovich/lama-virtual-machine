  $ "$LAMA_VM" "$BYTECODE_DIR/bytecode/string-table-suffix.bc" 2>stderr
  [1]
  $ cat stderr
  At string-table-suffix.bc 0x00000009, in string-table-suffix.__entry_point
  Translation error: unsupported instruction STRING
