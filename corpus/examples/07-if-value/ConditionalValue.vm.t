  $ "$LAMA_VM" "$BYTECODE_DIR/examples/07-if-value/ConditionalValue.bc" 2>stderr
  [1]
  $ cat stderr
  module 'ConditionalValue:3': code at 0x0000002e: unsupported instruction CJMP_Z
