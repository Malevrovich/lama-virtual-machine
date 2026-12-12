  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/mutual-recursion/Parity.bc" 2>stderr
  [1]
  $ cat stderr
  At Parity.bc 0x00000061, in unnamed function at 0x00000048
  Translation error: unsupported instruction CJMP_Z
