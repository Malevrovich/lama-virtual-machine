  $ "$DUMPER" "$BYTECODE_DIR/examples/05-comparisons/Comparisons.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 0
  Number of imports: 1
  Number of public symbols: 0
  Code size: 83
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
  0x0000000e:	CONST	3
  0x00000013:	CONST	5
  0x00000018:	LT
  0x00000019:	CALL	extern "write" 1
  0x00000022:	DROP
  0x00000023:	CONST	3
  0x00000028:	CONST	5
  0x0000002d:	EQ
  0x0000002e:	CALL	extern "write" 1
  0x00000037:	DROP
  0x00000038:	LINE	2
  0x0000003d:	CONST	5
  0x00000042:	CONST	5
  0x00000047:	EQ
  0x00000048:	CALL	extern "write" 1
  0x00000051:	END
  0x00000052:	EOF
