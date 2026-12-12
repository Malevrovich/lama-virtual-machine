  $ "$LAMA_VM" "$BYTECODE_DIR/examples/08-while/WhileLoop.bc" 2>stderr
  [1]
  $ cat stderr
  module 'WhileLoop:1': code at 0x00000019: unsupported instruction JMP
