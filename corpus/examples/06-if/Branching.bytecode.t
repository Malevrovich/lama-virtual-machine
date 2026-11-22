  $ "$DUMPER" "$BYTECODE_DIR/examples/06-if/Branching.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 1
  Number of imports: 1
  Number of public symbols: 0
  Code size: 173
  String table:
     0x00000000: "write"
     0x00000006: "Std"
  Imports:
     "Std"
  Public functions:
  Public globals:
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	CONST	3
  0x0000000e:	LINE	1
  0x00000013:	ST_GLO	0
  0x00000018:	DROP
  0x00000019:	LINE	3
  0x0000001e:	LD_GLO	0
  0x00000023:	CONST	5
  0x00000028:	LT
  0x00000029:	CJMP_Z	0x00000042
  0x0000002e:	CONST	10
  0x00000033:	CALL	extern "write" 1
  0x0000003c:	DROP
  0x0000003d:	JMP	0x0000005b
  0x00000042:	LINE	5
  0x00000047:	CONST	20
  0x0000004c:	CALL	extern "write" 1
  0x00000055:	DROP
  0x00000056:	JMP	0x0000005b
  0x0000005b:	CONST	8
  0x00000060:	LINE	7
  0x00000065:	ST_GLO	0
  0x0000006a:	DROP
  0x0000006b:	LINE	10
  0x00000070:	LD_GLO	0
  0x00000075:	CONST	5
  0x0000007a:	LT
  0x0000007b:	CJMP_Z	0x00000093
  0x00000080:	CONST	10
  0x00000085:	CALL	extern "write" 1
  0x0000008e:	JMP	0x000000ab
  0x00000093:	LINE	12
  0x00000098:	CONST	20
  0x0000009d:	CALL	extern "write" 1
  0x000000a6:	JMP	0x000000ab
  0x000000ab:	END
  0x000000ac:	EOF
