  $ "$LAMA_VM" "$BYTECODE_DIR/examples/14-string/StringLiteral.bc" 2>stderr
  [1]
  $ cat stderr
  module 'StringLiteral': code at 0x00000009: unsupported instruction STRING
