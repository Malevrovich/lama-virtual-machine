  $ "$DUMPER" "$BYTECODE_DIR/examples/14-string/StringLiteral.bc"
  Version: 1
  Size of the string table (in bytes): 22
  Number of global variables: 1
  Number of imports: 1
  Number of public symbols: 0
  Code size: 81
  String table:
     0x00000000: "lama"
     0x00000005: "write"
     0x0000000b: "length"
     0x00000012: "Std"
  Imports:
     "Std"
  Public functions:
  Public globals:
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	STRING	"lama"
  0x0000000e:	LINE	1
  0x00000013:	ST_GLO	0
  0x00000018:	DROP
  0x00000019:	LINE	3
  0x0000001e:	LD_GLO	0
  0x00000023:	CALL	extern "length" 1
  0x0000002c:	CALL	extern "write" 1
  0x00000035:	DROP
  0x00000036:	LINE	4
  0x0000003b:	LD_GLO	0
  0x00000040:	CONST	0
  0x00000045:	ELEM
  0x00000046:	CALL	extern "write" 1
  0x0000004f:	END
  0x00000050:	EOF
