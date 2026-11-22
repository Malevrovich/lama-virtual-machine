  $ "$DUMPER" "$BYTECODE_DIR/examples/04-assignment-value/AssignmentValue.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 1
  Number of imports: 1
  Number of public symbols: 0
  Code size: 87
  String table:
     0x00000000: "write"
     0x00000006: "Std"
  Imports:
     "Std"
  Public functions:
  Public globals:
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	CONST	0
  0x0000000e:	LINE	1
  0x00000013:	ST_GLO	0
  0x00000018:	DROP
  0x00000019:	CONST	7
  0x0000001e:	LINE	3
  0x00000023:	ST_GLO	0
  0x00000028:	CALL	extern "write" 1
  0x00000031:	DROP
  0x00000032:	CONST	9
  0x00000037:	ST_GLO	0
  0x0000003c:	DROP
  0x0000003d:	LINE	4
  0x00000042:	LINE	5
  0x00000047:	LD_GLO	0
  0x0000004c:	CALL	extern "write" 1
  0x00000055:	END
  0x00000056:	EOF
