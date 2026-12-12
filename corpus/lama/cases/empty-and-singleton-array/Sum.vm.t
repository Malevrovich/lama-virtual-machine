  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/empty-and-singleton-array/Sum.bc" 2>stderr
  [1]
  $ cat stderr
  At Sum.bc 0x00000013, in Sum.__entry_point
  Translation error: unsupported instruction BARRAY
