  $ "$DUMPER" "$BYTECODE_DIR/examples/17-function-value/FunctionValue.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 1
  Number of imports: 1
  Number of public symbols: 0
  Code size: 81
  String table:
     0x00000000: "write"
     0x00000006: "Std"
  Imports:
     "Std"
  Public functions:
  Public globals:
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	CLOSURE	0x00000036 0
  0x00000012:	LINE	5
  0x00000017:	ST_GLO	0
  0x0000001c:	DROP
  0x0000001d:	LD_GLO	0
  0x00000022:	CONST	41
  0x00000027:	CALLC	1
  0x0000002c:	CALL	extern "write" 1
  0x00000035:	END
  0x00000036:	BEGIN	1 0
  0x0000003f:	LINE	1
  0x00000044:	LD_ARG	0
  0x00000049:	CONST	1
  0x0000004e:	ADD
  0x0000004f:	END
  0x00000050:	EOF
