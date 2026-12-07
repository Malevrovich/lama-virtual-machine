  $ "$LAMA_VM" "$BYTECODE_DIR/examples/18-closure/Closure.bc" 2>stderr
  [1]
  $ cat stderr
  module 'Closure:9': code at 0x0000001c: unsupported instruction ST_GLO
