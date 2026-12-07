  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/external-global-sharing/Main.bc" 2>stderr
  [1]
  $ cat stderr
  module 'State:1': code at 0x00000013: unsupported instruction ST_GLO
