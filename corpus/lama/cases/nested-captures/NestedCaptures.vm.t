  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/nested-captures/NestedCaptures.bc" 2>stderr
  [1]
  $ cat stderr
  At NestedCaptures.bc 0x0000002c, in NestedCaptures.__entry_point
  Translation error: unsupported instruction CALLC
