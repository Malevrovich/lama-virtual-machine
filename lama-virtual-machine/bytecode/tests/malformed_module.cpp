#include <gtest/gtest.h>
#include <unistd.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "bytecode/bytecode_module.hpp"
#include "bytecode_file.hpp"
#include "opcode.hpp"

namespace lama {
namespace {
using namespace bytecode;
using SymbolFlag = BytecodeFile::PublicSymbol::Flag;

class MalformedModule : public testing::Test {
 protected:
  BytecodeFile file;
  BytecodeModule module;

  void SetUp() override {
    const char* root = std::getenv("LAMA_TEST_BYTECODE_DIR");
    ASSERT_NE(root, nullptr);
    const auto seed = std::filesystem::path(root) / "lama/cases/module-loading/ModuleLoading.bc";
    module = LoadBytecodeModule(seed);
    file = LoadBytecodeFile(seed);

    auto name = (std::filesystem::temp_directory_path() / "lama-malformed-XXXXXX").string();
    const int fd = mkstemp(name.data());
    ASSERT_NE(fd, -1);
    output_ = name;
    ASSERT_EQ(close(fd), 0);
  }

  void TearDown() override {
    if (!output_.empty()) std::filesystem::remove(output_);
  }

  // Locate instructions in the seed before changing its layout.
  std::size_t Offset(Opcode opcode) const {
    for (const auto& entry : module.code) {
      if (file.code.at(entry.byte_offset) == static_cast<std::byte>(opcode)) return entry.byte_offset;
    }
    throw std::logic_error("expected opcode is missing from ModuleLoading.bc");
  }

  BytecodeFile::PublicSymbol& Export(SymbolFlag flag) {
    const auto it = std::ranges::find(file.public_symbols, flag, &BytecodeFile::PublicSymbol::flag);
    if (it == file.public_symbols.end()) throw std::logic_error("missing export in ModuleLoading.bc");
    return *it;
  }

  const InstructionSequence::Entry& Closure(bool has_captures) const {
    for (const auto& entry : module.code) {
      const auto* closure = entry.instruction.TryAs<op::Closure>();
      if (closure && !closure->captures.empty() == has_captures) return entry;
    }
    throw std::logic_error("expected closure is missing from ModuleLoading.bc");
  }

  void WriteInt32(std::size_t offset, std::int32_t value) {
    const auto bits = static_cast<std::uint32_t>(value);
    for (std::size_t i = 0; i < sizeof(bits); ++i) {
      file.code.at(offset + i) = static_cast<std::byte>((bits >> (8 * i)) & 0xff);
    }
  }

  void ExpectRejected(std::string_view reason, std::optional<std::size_t> truncate_to = {}) {
    SaveBytecodeFile(output_, file);
    if (truncate_to) std::filesystem::resize_file(output_, *truncate_to);
    try {
      LoadBytecodeModule(output_);
      FAIL() << "Loaded malformed module; expected: " << reason;
    } catch (const std::runtime_error& error) {
      EXPECT_NE(std::string_view(error.what()).find(reason), std::string_view::npos) << error.what();
    }
  }

 private:
  std::filesystem::path output_;
};

TEST_F(MalformedModule, TruncatedHeader) { ExpectRejected("truncated bytecode header", 3); }

TEST_F(MalformedModule, UnsupportedVersion) {
  ++file.header.version;
  ExpectRejected("unsupported bytecode version");
}

TEST_F(MalformedModule, NegativeGlobals) {
  file.header.globals_count = -1;
  ExpectRejected("negative globals_count");
}

TEST_F(MalformedModule, TruncatedImport) {
  constexpr std::size_t header_size = 24;
  ExpectRejected("truncated imports section", header_size + file.string_table.size() + 2);
}

TEST_F(MalformedModule, EmptyCode) {
  file.code.clear();
  ExpectRejected("missing code section");
}

TEST_F(MalformedModule, MissingFinalEof) {
  file.code.pop_back();
  ExpectRejected("code section must end with byte 0xFF");
}

TEST_F(MalformedModule, UnterminatedString) {
  file.string_table.back() = std::byte{'x'};
  ExpectRejected("unterminated entry in string table");
}

TEST_F(MalformedModule, ImportNamePastTable) {
  file.imports.at(0).name_offset = file.header.string_table_size;
  ExpectRejected("name offset outside the string table");
}

TEST_F(MalformedModule, UnknownExportFlag) {
  file.public_symbols.at(0).flag = static_cast<SymbolFlag>(2);
  ExpectRejected("invalid flag");
}

TEST_F(MalformedModule, ExportedGlobalPastEnd) {
  Export(SymbolFlag::kGlobal).code_offset = file.header.globals_count;
  ExpectRejected("invalid global index");
}

TEST_F(MalformedModule, ExportedFunctionAtConst) {
  Export(SymbolFlag::kFunction).code_offset = Offset(Opcode::kConst);
  ExpectRejected("does not point to a function entry");
}

TEST_F(MalformedModule, StringLiteralPastTable) {
  WriteInt32(Offset(Opcode::kString) + 1, file.header.string_table_size);
  ExpectRejected("invalid string offset");
}

TEST_F(MalformedModule, ExternalCallMinInt) {
  WriteInt32(Offset(Opcode::kCall) + 1, std::numeric_limits<std::int32_t>::min());
  ExpectRejected("invalid string offset 2147483647");
}

TEST_F(MalformedModule, UnknownOpcode) {
  file.code.at(Offset(Opcode::kDrop)) = std::byte{0xfe};
  ExpectRejected("unknown opcode 0xfe");
}

TEST_F(MalformedModule, EarlyEof) {
  file.code.at(Offset(Opcode::kDrop)) = static_cast<std::byte>(Opcode::kEof);
  ExpectRejected("bytes after EOF");
}

TEST_F(MalformedModule, TruncatedConst) {
  // Replace the last END with CONST. Only the EOF byte remains for its four-byte operand.
  file.code.at(Offset(Opcode::kEof) - 1) = static_cast<std::byte>(Opcode::kConst);
  ExpectRejected("truncated operand");
}

TEST_F(MalformedModule, EofInsideConstOperand) {
  file.code.at(Offset(Opcode::kEof) - 1) = static_cast<std::byte>(Opcode::kConst);
  file.code.insert(file.code.end() - 1, 3, std::byte{0});
  ExpectRejected("missing EOF instruction");
}

TEST_F(MalformedModule, TruncatedCaptureList) {
  WriteInt32(Closure(true).byte_offset + 5, std::numeric_limits<std::int32_t>::max());
  ExpectRejected("truncated capture list");
}

TEST_F(MalformedModule, UnknownCaptureKind) {
  file.code.at(Closure(true).byte_offset + 9) = std::byte{4};  // First capture, after target and count.
  ExpectRejected("unknown capture kind 4");
}

TEST_F(MalformedModule, LocalSlotPastEnd) {
  WriteInt32(Offset(Opcode::kLdLoc) + 1, 1);  // makeAdder has one local.
  ExpectRejected("local slot out of range");
}

TEST_F(MalformedModule, ArgumentSlotPastEnd) {
  WriteInt32(Offset(Opcode::kLdArg) + 1, 1);  // makeAdder takes one argument.
  ExpectRejected("argument slot out of range");
}

TEST_F(MalformedModule, ClosureCaptureCount) {
  WriteInt32(Offset(Opcode::kBeginClosure) + 9, 2);  // add captures just bias.
  ExpectRejected("CLOSURE capture count disagrees with its target");
}

TEST_F(MalformedModule, InconsistentCaptureCountsAtPlainBegin) {
  const auto identity = std::get<InstructionIndex>(Closure(false).instruction.As<op::Closure>().target);
  // Both closures now target identity's BEGIN, one with a capture and one without.
  WriteInt32(Closure(true).byte_offset + 1, module.code[identity].byte_offset);
  ExpectRejected("CLOSURE capture count disagrees with its target");
}

TEST_F(MalformedModule, CallToEnd) {
  WriteInt32(Offset(Opcode::kCall) + 1, Offset(Opcode::kEnd));
  ExpectRejected("CALL target must be BEGIN");
}

TEST_F(MalformedModule, CallToClosureEntry) {
  const auto call = Offset(Opcode::kCall);
  const auto identity = std::get<InstructionIndex>(Closure(false).instruction.As<op::Closure>().target);
  const auto entry = module.code[identity].byte_offset;

  // identity is the final function. Give it an explicit zero-capture frame.
  file.code.at(entry) = static_cast<std::byte>(Opcode::kBeginClosure);
  file.code.insert(file.code.begin() + entry + 9, sizeof(std::int32_t), std::byte{0});
  ASSERT_NO_THROW(ValidateBytecodeModule(DecodeBytecodeModule(file)));

  WriteInt32(call + 1, entry);
  ExpectRejected("CALL target must be BEGIN");
}

TEST_F(MalformedModule, ClosureTargetsItself) {
  const auto closure = Closure(true).byte_offset;
  WriteInt32(closure + 1, closure);
  ExpectRejected("CLOSURE target must be a function entry");
}

TEST_F(MalformedModule, JumpToPreviousFunctionEnd) {
  const auto jump = Offset(Opcode::kJmp);
  const auto previous_end = Offset(Opcode::kEnd);
  ASSERT_LT(previous_end, jump);
  WriteInt32(jump + 1, previous_end);
  ExpectRejected("jump target outside function body");
}

TEST_F(MalformedModule, NestedBegin) {
  // END and DROP occupy one byte. Losing this END leaves the next BEGIN inside the function.
  file.code.at(Offset(Opcode::kEnd)) = static_cast<std::byte>(Opcode::kDrop);
  ExpectRejected("nested function entry");
}

TEST_F(MalformedModule, MissingEnd) {
  file.code.at(Offset(Opcode::kEof) - 1) = static_cast<std::byte>(Opcode::kDrop);
  ExpectRejected("missing END before EOF");
}

TEST_F(MalformedModule, DropOutsideFunction) {
  file.code.insert(file.code.end() - 1, static_cast<std::byte>(Opcode::kDrop));
  ExpectRejected("instruction outside function body");
}

}  // namespace
}  // namespace lama
