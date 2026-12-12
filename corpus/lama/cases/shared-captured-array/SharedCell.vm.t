  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/shared-captured-array/SharedCell.bc" 2>stderr
  [1]
  $ cat stderr
  At SharedCell.bc 0x0000000e, in SharedCell.__entry_point
  Translation error: unsupported instruction BARRAY
