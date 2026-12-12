  $ "$LAMA_VM" "$BYTECODE_DIR/examples/18-closure/Closure.bc" 2>stderr
  [1]
  $ cat stderr
  At Closure.bc 0x00000045, in Closure.__entry_point
  Translation error: unsupported instruction CALLC
