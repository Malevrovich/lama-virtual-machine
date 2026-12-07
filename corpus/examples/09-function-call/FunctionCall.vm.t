  $ "$LAMA_VM" "$BYTECODE_DIR/examples/09-function-call/FunctionCall.bc" 2>stderr
  [1]
  $ cat stderr
  module 'FunctionCall:1': code at 0x00000060: unsupported instruction LD_ARG
