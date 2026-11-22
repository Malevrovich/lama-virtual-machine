  $ "$DUMPER" "$BYTECODE_DIR/examples/15-sexp/SExpression.bc"
  Version: 1
  Size of the string table (in bytes): 16
  Number of global variables: 1
  Number of imports: 1
  Number of public symbols: 0
  Code size: 92
  String table:
     0x00000000: "Point"
     0x00000006: "write"
     0x0000000c: "Std"
  Imports:
     "Std"
  Public functions:
  Public globals:
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	CONST	10
  0x0000000e:	CONST	20
  0x00000013:	SEXP	"Point" 2
  0x0000001c:	LINE	1
  0x00000021:	ST_GLO	0
  0x00000026:	DROP
  0x00000027:	LINE	3
  0x0000002c:	LD_GLO	0
  0x00000031:	CONST	0
  0x00000036:	ELEM
  0x00000037:	CALL	extern "write" 1
  0x00000040:	DROP
  0x00000041:	LINE	4
  0x00000046:	LD_GLO	0
  0x0000004b:	CONST	1
  0x00000050:	ELEM
  0x00000051:	CALL	extern "write" 1
  0x0000005a:	END
  0x0000005b:	EOF
