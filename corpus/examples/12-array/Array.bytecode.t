  $ "$DUMPER" "$BYTECODE_DIR/examples/12-array/Array.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 1
  Number of imports: 1
  Number of public symbols: 0
  Code size: 93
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
  0x00000013:	CONST	30
  0x00000018:	BARRAY	3
  0x0000001d:	LINE	1
  0x00000022:	ST_GLO	0
  0x00000027:	DROP
  0x00000028:	LINE	3
  0x0000002d:	LD_GLO	0
  0x00000032:	CONST	0
  0x00000037:	ELEM
  0x00000038:	CALL	extern "write" 1
  0x00000041:	DROP
  0x00000042:	LINE	4
  0x00000047:	LD_GLO	0
  0x0000004c:	CONST	2
  0x00000051:	ELEM
  0x00000052:	CALL	extern "write" 1
  0x0000005b:	END
  0x0000005c:	EOF
