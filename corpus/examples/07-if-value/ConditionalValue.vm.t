  $ "$LAMA_VM" "$BYTECODE_DIR/examples/07-if-value/ConditionalValue.bc" 2>stderr
  [1]
  $ cat stderr
  At ConditionalValue.bc 0x0000002e, in ConditionalValue.__entry_point
  Translation error: unsupported instruction CJMP_Z
