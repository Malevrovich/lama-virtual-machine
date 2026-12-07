  $ "$LAMA_VM" "$BYTECODE_DIR/examples/13-array-mutation/ArrayMutation.bc" 2>stderr
  [1]
  $ cat stderr
  module 'ArrayMutation': code at 0x00000013: unsupported instruction BARRAY
