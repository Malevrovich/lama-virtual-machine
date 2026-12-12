#include "bytecode_file_test.hpp"
#include "diagnostics/error.hpp"
#include "dumper/module.hpp"

namespace lama::dumper {
namespace {

using bytecode_loader::test::SymbolFlag;
using distribution_bytecode::Opcode;

class MalformedListing : public bytecode_loader::test::BytecodeFileTest {
 protected:
  Module listing;

  void SetUp() override {
    BytecodeFileTest::SetUp();
    if (!HasFatalFailure()) listing = DecodeModule(module);
  }

  void ReadModule(const std::filesystem::path& path) const override { LoadModule(path); }

  const InstructionSequence::Entry& Closure(bool has_captures) const {
    for (const auto& entry : listing.code) {
      const auto* closure = entry.instruction.TryAs<op::Closure>();
      if (closure && !closure->captures.empty() == has_captures) return entry;
    }
    throw diagnostics::Error("expected closure is missing from ModuleLoading.bc");
  }
};

TEST_F(MalformedListing, ExportedFunctionAtConst) {
  Export(SymbolFlag::kFunction).code_offset = Offset(Opcode::kConst);
  ExpectRejected("does not point to a function entry");
}

TEST_F(MalformedListing, StringLiteralPastTable) {
  WriteInt32(Offset(Opcode::kString) + 1, file.header.string_table_size);
  ExpectRejected("invalid string offset");
}

TEST_F(MalformedListing, ExternalCallMinInt) {
  WriteInt32(Offset(Opcode::kCall) + 1, std::numeric_limits<std::int32_t>::min());
  ExpectRejected("invalid string offset 2147483647");
}

TEST_F(MalformedListing, EarlyEof) {
  file.code.at(Offset(Opcode::kDrop)) = static_cast<std::byte>(Opcode::kEof);
  ExpectRejected("bytes after EOF");
}

TEST_F(MalformedListing, EofInsideConstOperand) {
  file.code.at(Offset(Opcode::kEof) - 1) = static_cast<std::byte>(Opcode::kConst);
  file.code.insert(file.code.end() - 1, 3, std::byte{0});
  ExpectRejected("missing EOF instruction");
}

TEST_F(MalformedListing, LocalSlotPastEnd) {
  WriteInt32(Offset(Opcode::kLdLoc) + 1, 1);  // makeAdder has one local.
  ExpectRejected("local slot out of range");
}

TEST_F(MalformedListing, ArgumentSlotPastEnd) {
  WriteInt32(Offset(Opcode::kLdArg) + 1, 1);  // makeAdder takes one argument.
  ExpectRejected("argument slot out of range");
}

TEST_F(MalformedListing, ClosureCaptureCount) {
  WriteInt32(Offset(Opcode::kBeginClosure) + 9, 2);  // add captures just bias.
  ExpectRejected("CLOSURE capture count disagrees with its target");
}

TEST_F(MalformedListing, InconsistentCaptureCountsAtPlainBegin) {
  const auto identity = std::get<InstructionIndex>(Closure(false).instruction.As<op::Closure>().target);
  // Both closures now target identity's BEGIN, one with a capture and one without.
  WriteInt32(Closure(true).byte_offset + 1, listing.code[identity].byte_offset);
  ExpectRejected("CLOSURE capture count disagrees with its target");
}

TEST_F(MalformedListing, CallToEnd) {
  WriteInt32(Offset(Opcode::kCall) + 1, Offset(Opcode::kEnd));
  ExpectRejected("CALL target must be BEGIN");
}

TEST_F(MalformedListing, CallToClosureEntry) {
  const auto call = Offset(Opcode::kCall);
  const auto identity = std::get<InstructionIndex>(Closure(false).instruction.As<op::Closure>().target);
  const auto entry = listing.code[identity].byte_offset;

  // identity is the final function. Give it an explicit zero-capture frame.
  file.code.at(entry) = static_cast<std::byte>(Opcode::kBeginClosure);
  file.code.insert(file.code.begin() + entry + 9, sizeof(std::int32_t), std::byte{0});
  ASSERT_NO_THROW(ValidateModule(DecodeModule(LoadSavedFile())));

  WriteInt32(call + 1, entry);
  ExpectRejected("CALL target must be BEGIN");
}

TEST_F(MalformedListing, ClosureTargetsItself) {
  const auto closure = Closure(true).byte_offset;
  WriteInt32(closure + 1, closure);
  ExpectRejected("CLOSURE target must be a function entry");
}

TEST_F(MalformedListing, JumpToPreviousFunctionEnd) {
  const auto jump = Offset(Opcode::kJmp);
  const auto previous_end = Offset(Opcode::kEnd);
  ASSERT_LT(previous_end, jump);
  WriteInt32(jump + 1, previous_end);
  ExpectRejected("jump target outside function body");
}

TEST_F(MalformedListing, NestedBegin) {
  // END and DROP occupy one byte. Losing this END leaves the next BEGIN inside the function.
  file.code.at(Offset(Opcode::kEnd)) = static_cast<std::byte>(Opcode::kDrop);
  ExpectRejected("nested function entry");
}

TEST_F(MalformedListing, MissingEnd) {
  file.code.at(Offset(Opcode::kEof) - 1) = static_cast<std::byte>(Opcode::kDrop);
  ExpectRejected("missing END before EOF");
}

TEST_F(MalformedListing, DropOutsideFunction) {
  file.code.insert(file.code.end() - 1, static_cast<std::byte>(Opcode::kDrop));
  ExpectRejected("instruction outside function body");
}

}  // namespace
}  // namespace lama::dumper
