  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/indirect-dispatch/Dispatch.bc" 2>stderr
  [1]
  $ cat stderr
  At Dispatch.bc 0x00000009, in Dispatch.__entry_point
  Translation error: unsupported instruction CLOSURE
