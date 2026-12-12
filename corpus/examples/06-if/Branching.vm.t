  $ "$LAMA_VM" "$BYTECODE_DIR/examples/06-if/Branching.bc" 2>stderr
  [1]
  $ cat stderr
  At Branching.bc 0x00000029, in Branching.__entry_point
  Translation error: unsupported instruction CJMP_Z
