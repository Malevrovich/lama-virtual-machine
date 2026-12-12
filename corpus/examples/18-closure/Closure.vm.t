  $ "$LAMA_VM" "$BYTECODE_DIR/examples/18-closure/Closure.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Closure:10': code at 0x00000045: unsupported instruction CALLC
