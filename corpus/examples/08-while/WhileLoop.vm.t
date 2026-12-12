  $ "$LAMA_VM" "$BYTECODE_DIR/examples/08-while/WhileLoop.bc" 2>stderr
  [1]
  $ cat stderr
  At WhileLoop.bc 0x00000019, in WhileLoop.__entry_point
  Translation error: unsupported instruction JMP
