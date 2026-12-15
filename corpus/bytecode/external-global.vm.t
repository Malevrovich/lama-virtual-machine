  $ "$LAMA_VM" "$BYTECODE_DIR/bytecode/external-global.bc" 2>stderr
  [1]
  $ cat stderr
  At external-global.bc 0x0000000f, in external-global.__entry_point
  Linking error: unknown external global 'sysargs'
