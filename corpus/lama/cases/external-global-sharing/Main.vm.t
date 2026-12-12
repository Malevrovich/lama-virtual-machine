  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/external-global-sharing/Main.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Main:3': code at 0x00000013: LD_GLO of an external global is unsupported
