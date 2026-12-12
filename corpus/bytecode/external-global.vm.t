  $ "$LAMA_VM" "$BYTECODE_DIR/bytecode/external-global.bc" 2>stderr
  [1]
  $ cat stderr
  At external-global.bc 0x00000009, in external-global.__entry_point
  Translation error: unsupported instruction STRING
