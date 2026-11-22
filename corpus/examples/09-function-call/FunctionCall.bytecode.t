  $ "$DUMPER" "$BYTECODE_DIR/examples/09-function-call/FunctionCall.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 0
  Number of imports: 1
  Number of public symbols: 0
  Code size: 114
  String table:
     0x00000000: "write"
     0x00000006: "Std"
  Imports:
     "Std"
  Public functions:
  Public globals:
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	LINE	3
  0x0000000e:	LINE	5
  0x00000013:	CONST	10
  0x00000018:	CONST	3
  0x0000001d:	CALL	0x00000052 2
  0x00000026:	CALL	extern "write" 1
  0x0000002f:	DROP
  0x00000030:	LINE	6
  0x00000035:	CONST	3
  0x0000003a:	CONST	10
  0x0000003f:	CALL	0x00000052 2
  0x00000048:	CALL	extern "write" 1
  0x00000051:	END
  0x00000052:	BEGIN	2 0
  0x0000005b:	LINE	1
  0x00000060:	LD_ARG	0
  0x00000065:	LINE	2
  0x0000006a:	LD_ARG	1
  0x0000006f:	SUB
  0x00000070:	END
  0x00000071:	EOF
