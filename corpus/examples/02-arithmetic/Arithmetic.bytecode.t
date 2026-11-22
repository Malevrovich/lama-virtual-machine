  $ "$DUMPER" "$BYTECODE_DIR/examples/02-arithmetic/Arithmetic.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 0
  Number of imports: 1
  Number of public symbols: 0
  Code size: 48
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
  0x0000000e:	CONST	2
  0x00000013:	CONST	3
  0x00000018:	ADD
  0x00000019:	CONST	10
  0x0000001e:	CONST	4
  0x00000023:	SUB
  0x00000024:	MUL
  0x00000025:	CALL	extern "write" 1
  0x0000002e:	END
  0x0000002f:	EOF
