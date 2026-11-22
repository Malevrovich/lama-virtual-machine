  $ "$DUMPER" "$BYTECODE_DIR/examples/21-public-symbols/PublicSymbols.bc"
  Version: 1
  Size of the string table (in bytes): 41
  Number of global variables: 1
  Number of imports: 1
  Number of public symbols: 2
  Code size: 75
  String table:
     0x00000000: "write"
     0x00000006: "exportedFunction"
     0x00000017: "exportedValue"
     0x00000025: "Std"
  Imports:
     "Std"
  Public functions:
     0x00000036: "exportedFunction"
  Public globals:
     0: "exportedValue"
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	CONST	42
  0x0000000e:	LINE	1
  0x00000013:	ST_GLO	0
  0x00000018:	DROP
  0x00000019:	LINE	5
  0x0000001e:	LINE	7
  0x00000023:	CALL	0x00000036 0
  0x0000002c:	CALL	extern "write" 1
  0x00000035:	END
  0x00000036:	BEGIN	0 0
  0x0000003f:	LINE	3
  0x00000044:	LD_GLO	0
  0x00000049:	END
  0x0000004a:	EOF
