  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/external-global-sharing/Main.bc" 2>stderr
  [1]
  $ cat stderr
  At Main.bc 0x00000013, in Main.__entry_point
  Translation error: LD_GLO of an external global is unsupported
