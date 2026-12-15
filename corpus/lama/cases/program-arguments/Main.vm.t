  $ lib="$BYTECODE_DIR/lama/cases/program-arguments"
  $ cp "$lib/Main.bc" .
  $ "$LAMA_VM" -I "$lib" ./Main.bc one "two words" ""
  initial count: 4
  [0] "./Main.bc"
  [1] "one"
  [2] "two words"
  [3] ""
  new count: 1
