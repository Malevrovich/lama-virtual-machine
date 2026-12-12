  $ "$LAMA_VM" "$BYTECODE_DIR/lama/cases/module-loading/ModuleLoading.bc" 2>stderr
  [1]
  $ cat stderr
  At ModuleLoading.bc 0x00000009, in ModuleLoading.__entry_point
  Translation error: unsupported instruction STRING
