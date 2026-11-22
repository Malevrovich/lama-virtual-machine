  $ "$DUMPER" "$BYTECODE_DIR/examples/08-while/WhileLoop.bc"
  Version: 1
  Size of the string table (in bytes): 10
  Number of global variables: 1
  Number of imports: 1
  Number of public symbols: 0
  Code size: 119
  String table:
     0x00000000: "write"
     0x00000006: "Std"
  Imports:
     "Std"
  Public functions:
  Public globals:
  Code:
  0x00000000:	BEGIN	2 0
  0x00000009:	CONST	1
  0x0000000e:	LINE	1
  0x00000013:	ST_GLO	0
  0x00000018:	DROP
  0x00000019:	JMP	0x00000048
  0x0000001e:	LINE	4
  0x00000023:	LD_GLO	0
  0x00000028:	CALL	extern "write" 1
  0x00000031:	DROP
  0x00000032:	LINE	5
  0x00000037:	LD_GLO	0
  0x0000003c:	CONST	1
  0x00000041:	ADD
  0x00000042:	ST_GLO	0
  0x00000047:	DROP
  0x00000048:	LINE	3
  0x0000004d:	LD_GLO	0
  0x00000052:	CONST	3
  0x00000057:	LE
  0x00000058:	CJMP_NZ	0x0000001e
  0x0000005d:	LINE	6
  0x00000062:	LINE	7
  0x00000067:	LD_GLO	0
  0x0000006c:	CALL	extern "write" 1
  0x00000075:	END
  0x00000076:	EOF
