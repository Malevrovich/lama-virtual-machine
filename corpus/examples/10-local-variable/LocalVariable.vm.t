  $ "$LAMA_VM" "$BYTECODE_DIR/examples/10-local-variable/LocalVariable.bc" 2>stderr
  [1]
  $ cat stderr
  module 'LocalVariable:1': code at 0x00000013: unsupported instruction ST_GLO
