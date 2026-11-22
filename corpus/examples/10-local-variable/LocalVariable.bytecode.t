  $ "$DUMPER" "$BYTECODE_DIR/examples/10-local-variable/LocalVariable.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 1
  Number of imports: 1
  Number of public symbols: 0
  Code size: 117
  String table:
     0x00000000: "write"
     0x00000006: "Std"
  Imports:
     "Std"
  Public functions:
  Public globals:
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	CONST	100
  0x0000000e:	LINE	1
  0x00000013:	ST_GLO	0
  0x00000018:	DROP
  0x00000019:	LINE	6
  0x0000001e:	LINE	8
  0x00000023:	CONST	7
  0x00000028:	CALL	0x0000004f 1
  0x00000031:	CALL	extern "write" 1
  0x0000003a:	DROP
  0x0000003b:	LINE	9
  0x00000040:	LD_GLO	0
  0x00000045:	CALL	extern "write" 1
  0x0000004e:	END
  0x0000004f:	BEGIN	1 1
  0x00000058:	LD_ARG	0
  0x0000005d:	CONST	1
  0x00000062:	ADD
  0x00000063:	LINE	4
  0x00000068:	ST_LOC	0
  0x0000006d:	DROP
  0x0000006e:	LD_LOC	0
  0x00000073:	END
  0x00000074:	EOF
