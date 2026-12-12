  $ "$LAMA_VM" "$BYTECODE_DIR/examples/17-function-value/FunctionValue.bc" 2>stderr
  [1]
  $ cat stderr
  At FunctionValue.bc 0x00000009, in FunctionValue.__entry_point
  Translation error: unsupported instruction CLOSURE
