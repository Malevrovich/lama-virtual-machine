  $ "$DUMPER" "$BYTECODE_DIR/examples/19-higher-order/HigherOrder.bc"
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
  0x00000009:	LINE	7
  0x0000000e:	LINE	9
  0x00000013:	CLOSURE	0x00000034 0
  0x0000001c:	CONST	40
  0x00000021:	CALL	0x0000004e 2
  0x0000002a:	CALL	extern "write" 1
  0x00000033:	END
  0x00000034:	BEGIN	1 0
  0x0000003d:	LINE	5
  0x00000042:	LD_ARG	0
  0x00000047:	CONST	1
  0x0000004c:	ADD
  0x0000004d:	END
  0x0000004e:	BEGIN	2 0
  0x00000057:	LD_ARG	0
  0x0000005c:	LD_ARG	0
  0x00000061:	LD_ARG	1
  0x00000066:	CALLC	1
  0x0000006b:	CALLC	1
  0x00000070:	END
  0x00000071:	EOF
