  $ "$DUMPER" "$BYTECODE_DIR/examples/18-closure/Closure.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 2
  Number of imports: 1
  Number of public symbols: 0
  Code size: 199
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
  0x0000000e:	CALL	0x00000086 1
  0x00000017:	LINE	9
  0x0000001c:	ST_GLO	0
  0x00000021:	DROP
  0x00000022:	CONST	20
  0x00000027:	CALL	0x00000086 1
  0x00000030:	LINE	10
  0x00000035:	ST_GLO	1
  0x0000003a:	DROP
  0x0000003b:	LD_GLO	0
  0x00000040:	CONST	1
  0x00000045:	CALLC	1
  0x0000004a:	CALL	extern "write" 1
  0x00000053:	DROP
  0x00000054:	LD_GLO	1
  0x00000059:	CONST	1
  0x0000005e:	CALLC	1
  0x00000063:	CALL	extern "write" 1
  0x0000006c:	DROP
  0x0000006d:	LD_GLO	0
  0x00000072:	CONST	2
  0x00000077:	CALLC	1
  0x0000007c:	CALL	extern "write" 1
  0x00000085:	END
  0x00000086:	BEGIN	1 0
  0x0000008f:	LINE	4
  0x00000094:	CLOSURE	0x000000a3 1 ARG	0
  0x000000a2:	END
  0x000000a3:	BEGIN_CLOSURE	1 0 1
  0x000000b0:	LINE	2
  0x000000b5:	LD_CLO	0
  0x000000ba:	LINE	3
  0x000000bf:	LD_ARG	0
  0x000000c4:	ADD
  0x000000c5:	END
  0x000000c6:	EOF
