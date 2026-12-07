  $ "$LAMA_VM" "$BYTECODE_DIR/examples/04-assignment-value/AssignmentValue.bc" 2>stderr
  [1]
  $ cat stderr
  module 'AssignmentValue:1': code at 0x00000013: unsupported instruction ST_GLO
