  $ "$LAMA_VM" "$BYTECODE_DIR/examples/12-array/Array.bc" 2>stderr
  [1]
  $ cat stderr
  At Array.bc 0x00000018, in Array.__entry_point
  Translation error: unsupported instruction BARRAY
