  $ "$LAMA_VM" "$BYTECODE_DIR/examples/19-higher-order/HigherOrder.bc" 2>stderr
  [1]
  $ cat stderr
  At HigherOrder.bc 0x00000013, in HigherOrder.__entry_point
  Translation error: unsupported instruction CLOSURE
