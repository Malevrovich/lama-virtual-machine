  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/nested-patterns/Unpack.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Unpack:9': code at 0x0000001d: unsupported instruction BARRAY
