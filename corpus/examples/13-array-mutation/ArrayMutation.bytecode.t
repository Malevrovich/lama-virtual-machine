  $ "$DUMPER" "$BYTECODE_DIR/examples/13-array-mutation/ArrayMutation.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 2
  Number of imports: 1
  Number of public symbols: 0
  Code size: 126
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
  0x0000000e:	CONST	20
  0x00000013:	BARRAY	2
  0x00000018:	LINE	1
  0x0000001d:	ST_GLO	0
  0x00000022:	DROP
  0x00000023:	LD_GLO	0
  0x00000028:	LINE	2
  0x0000002d:	ST_GLO	1
  0x00000032:	DROP
  0x00000033:	LD_GLO	1
  0x00000038:	CONST	0
  0x0000003d:	CONST	99
  0x00000042:	STA
  0x00000043:	DROP
  0x00000044:	LINE	4
  0x00000049:	LINE	5
  0x0000004e:	LD_GLO	0
  0x00000053:	CONST	0
  0x00000058:	ELEM
  0x00000059:	CALL	extern "write" 1
  0x00000062:	DROP
  0x00000063:	LINE	6
  0x00000068:	LD_GLO	1
  0x0000006d:	CONST	0
  0x00000072:	ELEM
  0x00000073:	CALL	extern "write" 1
  0x0000007c:	END
  0x0000007d:	EOF
