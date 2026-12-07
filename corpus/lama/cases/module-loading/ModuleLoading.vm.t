  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/module-loading/ModuleLoading.bc" 2>stderr
  [1]
  $ cat stderr
  module 'ModuleLoading': code at 0x00000009: unsupported instruction STRING
