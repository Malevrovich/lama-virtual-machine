  $ "$LAMA_VM" "$BYTECODE_DIR/examples/11-recursion/Recursion.bc" 2>stderr
  [1]
  $ cat stderr
  At Recursion.bc 0x00000061, in unnamed function at 0x00000048
  Translation error: unsupported instruction CJMP_Z
