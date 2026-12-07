  $ "$LAMA_VM" "$BYTECODE_DIR/examples/21-public-symbols/PublicSymbols.bc" 2>stderr
  [1]
  $ cat stderr
  module 'PublicSymbols:1': code at 0x00000013: unsupported instruction ST_GLO
