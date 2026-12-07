  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/empty-and-singleton-array/Sum.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Sum:10': code at 0x00000013: unsupported instruction BARRAY
