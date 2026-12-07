  $ "$LAMA_VM" "$BYTECODE_DIR/bytecode/external-global.bc" 2>stderr
  [1]
  $ cat stderr
  module 'external-global': code at 0x00000009: unsupported instruction STRING
