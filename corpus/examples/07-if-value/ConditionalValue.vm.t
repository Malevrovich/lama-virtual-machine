  $ "$LAMA_VM" "$BYTECODE_DIR/examples/07-if-value/ConditionalValue.bc" 2>stderr
  [1]
  $ cat stderr
  module 'ConditionalValue:1': code at 0x00000013: unsupported instruction ST_GLO
