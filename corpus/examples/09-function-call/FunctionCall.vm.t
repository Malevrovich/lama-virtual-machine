  $ "$LAMA_VM" "$BYTECODE_DIR/examples/09-function-call/FunctionCall.bc" 2>stderr
  [1]
  $ cat stderr
  module 'FunctionCall:5': code at 0x0000002f: unsupported instruction DROP
