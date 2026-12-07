  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/shared-captured-array/SharedCell.bc" 2>stderr
  [1]
  $ cat stderr
  module 'SharedCell': code at 0x0000000e: unsupported instruction BARRAY
