  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/indirect-dispatch/Dispatch.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Dispatch': code at 0x00000009: unsupported instruction CLOSURE
