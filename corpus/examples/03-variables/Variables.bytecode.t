  $ "$DUMPER" "$BYTECODE_DIR/examples/03-variables/Variables.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 1
  Number of imports: 1
  Number of public symbols: 0
  Code size: 88
  String table:
     0x00000000: "write"
     0x00000006: "Std"
  Imports:
     "Std"
  Public functions:
  Public globals:
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	CONST	10
  0x0000000e:	LINE	1
  0x00000013:	ST_GLO	0
  0x00000018:	DROP
  0x00000019:	LINE	3
  0x0000001e:	LD_GLO	0
  0x00000023:	CALL	extern "write" 1
  0x0000002c:	DROP
  0x0000002d:	LINE	4
  0x00000032:	LD_GLO	0
  0x00000037:	CONST	5
  0x0000003c:	ADD
  0x0000003d:	ST_GLO	0
  0x00000042:	DROP
  0x00000043:	LINE	5
  0x00000048:	LD_GLO	0
  0x0000004d:	CALL	extern "write" 1
  0x00000056:	END
  0x00000057:	EOF
