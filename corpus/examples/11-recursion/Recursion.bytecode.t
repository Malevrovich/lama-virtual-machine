  $ "$DUMPER" "$BYTECODE_DIR/examples/11-recursion/Recursion.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 0
  Number of imports: 1
  Number of public symbols: 0
  Code size: 155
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
  0x00000013:	CONST	0
  0x00000018:	CALL	0x00000048 1
  0x00000021:	CALL	extern "write" 1
  0x0000002a:	DROP
  0x0000002b:	LINE	10
  0x00000030:	CONST	4
  0x00000035:	CALL	0x00000048 1
  0x0000003e:	CALL	extern "write" 1
  0x00000047:	END
  0x00000048:	BEGIN	1 0
  0x00000051:	LINE	2
  0x00000056:	LD_ARG	0
  0x0000005b:	CONST	1
  0x00000060:	LE
  0x00000061:	CJMP_Z	0x00000070
  0x00000066:	CONST	1
  0x0000006b:	JMP	0x00000099
  0x00000070:	LINE	4
  0x00000075:	LD_ARG	0
  0x0000007a:	LINE	5
  0x0000007f:	LD_ARG	0
  0x00000084:	CONST	1
  0x00000089:	SUB
  0x0000008a:	CALL	0x00000048 1
  0x00000093:	MUL
  0x00000094:	JMP	0x00000099
  0x00000099:	END
  0x0000009a:	EOF
