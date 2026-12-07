  $ "$LAMA_VM" "$BYTECODE_DIR/examples/12-array/Array.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Array': code at 0x00000018: unsupported instruction BARRAY
