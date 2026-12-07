  $ "$LAMA_VM" "$BYTECODE_DIR/examples/19-higher-order/HigherOrder.bc" 2>stderr
  [1]
  $ cat stderr
  module 'HigherOrder:9': code at 0x00000013: unsupported instruction CLOSURE
