#include "bytecode_file_test.hpp"

namespace lama::bytecode_loader::test {
namespace {

using distribution_bytecode::Opcode;

using MalformedFile = BytecodeFileTest;

TEST_F(MalformedFile, TruncatedHeader) { ExpectRejected("truncated bytecode header", 3); }

TEST_F(MalformedFile, UnsupportedVersion) {
  ++file.header.version;
  ExpectRejected("unsupported bytecode version");
}

TEST_F(MalformedFile, NegativeGlobals) {
  file.header.globals_count = -1;
  ExpectRejected("negative globals_count");
}

TEST_F(MalformedFile, TruncatedImport) {
  constexpr std::size_t header_size = 24;
  ExpectRejected("truncated imports section", header_size + file.string_table.size() + 2);
}

TEST_F(MalformedFile, EmptyCode) {
  file.code.clear();
  ExpectRejected("missing code section");
}

TEST_F(MalformedFile, MissingFinalEof) {
  file.code.pop_back();
  ExpectRejected("code section must end with byte 0xFF");
}

TEST_F(MalformedFile, UnterminatedString) {
  file.string_table.back() = std::byte{'x'};
  ExpectRejected("unterminated entry in string table");
}

TEST_F(MalformedFile, ImportNamePastTable) {
  file.imports.at(0).name_offset = file.header.string_table_size;
  ExpectRejected("name offset outside the string table");
}

TEST_F(MalformedFile, UnknownExportFlag) {
  file.public_symbols.at(0).flag = static_cast<SymbolFlag>(2);
  ExpectRejected("invalid flag");
}

TEST_F(MalformedFile, ExportedGlobalPastEnd) {
  Export(SymbolFlag::kGlobal).code_offset = file.header.globals_count;
  ExpectRejected("invalid global index");
}

TEST_F(MalformedFile, UnknownOpcode) {
  file.code.at(Offset(Opcode::kDrop)) = std::byte{0xfe};
  ExpectDecodeRejected(Offset(Opcode::kDrop), "unknown opcode 0xfe");
}

TEST_F(MalformedFile, TruncatedConst) {
  // Replace the last END with CONST. Only the EOF byte remains for its four-byte operand.
  file.code.at(Offset(Opcode::kEof) - 1) = static_cast<std::byte>(Opcode::kConst);
  ExpectDecodeRejected(Offset(Opcode::kEof) - 1, "truncated operand");
}

TEST_F(MalformedFile, TruncatedCaptureList) {
  WriteInt32(ClosureOffset(true) + 5, std::numeric_limits<std::int32_t>::max());
  ExpectDecodeRejected(ClosureOffset(true), "truncated capture list");
}

TEST_F(MalformedFile, UnknownCaptureKind) {
  file.code.at(ClosureOffset(true) + 9) = std::byte{4};  // First capture, after target and count.
  ExpectDecodeRejected(ClosureOffset(true), "unknown capture kind 4");
}

}  // namespace
}  // namespace lama::bytecode_loader::test
