  $ "$LAMA_VM" "$BYTECODE_DIR/examples/14-string/StringLiteral.bc" 2>stderr
  [1]
  $ cat stderr
  At StringLiteral.bc 0x00000009, in StringLiteral.__entry_point
  Translation error: unsupported instruction STRING
