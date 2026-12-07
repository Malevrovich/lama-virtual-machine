  $ "$LAMA_VM" "$BYTECODE_DIR/examples/17-function-value/FunctionValue.bc" 2>stderr
  [1]
  $ cat stderr
  module 'FunctionValue': code at 0x00000009: unsupported instruction CLOSURE
