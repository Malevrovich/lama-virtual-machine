  $ "$LAMA_VM" "$BYTECODE_DIR/examples/13-array-mutation/ArrayMutation.bc" 2>stderr
  [1]
  $ cat stderr
  At ArrayMutation.bc 0x00000013, in ArrayMutation.__entry_point
  Translation error: unsupported instruction BARRAY
