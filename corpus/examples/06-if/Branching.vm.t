  $ "$LAMA_VM" "$BYTECODE_DIR/examples/06-if/Branching.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Branching:1': code at 0x00000013: unsupported instruction ST_GLO
