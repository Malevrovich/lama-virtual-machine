  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/nested-captures/NestedCaptures.bc" 2>stderr
  [1]
  $ cat stderr
  module 'NestedCaptures:10': code at 0x0000002c: unsupported instruction CALLC
