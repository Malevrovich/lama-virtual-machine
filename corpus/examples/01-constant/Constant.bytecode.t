  $ "$DUMPER" "$BYTECODE_DIR/examples/01-constant/Constant.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 0
  Number of imports: 1
  Number of public symbols: 0
  Code size: 30
  String table:
     0x00000000: "write"
     0x00000006: "Std"
  Imports:
     "Std"
  Public functions:
  Public globals:
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	LINE	1
  0x0000000e:	CONST	42
  0x00000013:	CALL	extern "write" 1
  0x0000001c:	END
  0x0000001d:	EOF
