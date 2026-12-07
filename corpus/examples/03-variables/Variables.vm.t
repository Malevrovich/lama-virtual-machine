  $ "$LAMA_VM" "$BYTECODE_DIR/examples/03-variables/Variables.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Variables:1': code at 0x00000013: unsupported instruction ST_GLO
