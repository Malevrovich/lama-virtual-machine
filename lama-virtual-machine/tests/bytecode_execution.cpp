#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unistd.h>

#include <gtest/gtest.h>

#include "bytecode_file_test.hpp"
#include "code_bytes.hpp"
#include "diagnostics/cli.hpp"

namespace lama {
namespace {

using bytecode_loader::test::BytecodeFileTest;
using bytecode_loader::test::SymbolFlag;
using distribution_bytecode::Opcode;
using distribution_bytecode::test::CodeBytes;

constexpr std::int32_t kFirstExternal = -1;  // A reference to string-table offset zero.

std::int32_t AppendString(BytecodeFile& module, std::string_view value) {
  const auto offset = module.header.string_table_size;
  const auto bytes = std::as_bytes(std::span(value));
  module.string_table.insert(module.string_table.end(), bytes.begin(), bytes.end());
  module.string_table.push_back(std::byte{0});
  module.header.string_table_size = static_cast<std::int32_t>(module.string_table.size());
  return offset;
}

void AddImport(BytecodeFile& module, std::string_view name) {
  module.imports.push_back({.name_offset = AppendString(module, name)});
  ++module.header.imports_count;
}

void ExportFunction(BytecodeFile& module, std::string_view name, std::int32_t entry) {
  module.public_symbols.push_back(
      {.name_offset = AppendString(module, name), .code_offset = entry, .flag = SymbolFlag::kFunction});
  ++module.header.public_symbols_count;
}

[[noreturn]] void ExecVm(const char* executable, const std::filesystem::path& path, bool debug) {
  if (debug)
    execl(executable, executable, "--debug", path.c_str(), static_cast<char*>(nullptr));
  else
    execl(executable, executable, path.c_str(), static_cast<char*>(nullptr));
  std::perror(executable);
  _exit(127);
}

class BytecodeExecutionTest : public BytecodeFileTest {
 protected:
  void SetUp() override {
    // The child needs to inherit the prepared files and stdout capture.
    GTEST_FLAG_SET(death_test_style, "fast");
    SetUpWithSeed("examples/01-constant/Constant.bc");
  }

  BytecodeFile MakeModule(const CodeBytes& code) const {
    const auto bytes = code.View();
    return {.header = {.magic = file.header.magic, .version = file.header.version},
            .code = {bytes.begin(), bytes.end()}};
  }

  void ExpectVmExit(const std::filesystem::path& path, int exit_code, std::string_view stderr_pattern,
                    std::string_view expected_stdout = {}, bool debug = false) const {
    const char* executable = std::getenv("LAMA_VM");
    ASSERT_NE(executable, nullptr);

    testing::internal::CaptureStdout();
    EXPECT_EXIT(ExecVm(executable, path, debug), testing::ExitedWithCode(exit_code),
                testing::MatchesRegex(std::string(stderr_pattern)));
    EXPECT_EQ(testing::internal::GetCapturedStdout(), expected_stdout);
  }

  std::size_t SetUpImportChain(std::string_view target) {
    CodeBytes helper;
    helper.Op(Opcode::kBegin, {0, 0});
    helper.Op(Opcode::kConst, {0});
    helper.Op(Opcode::kEnd);
    helper.Op(Opcode::kEof);
    file = MakeModule(helper);
    ExportFunction(file, "helper", 0);
    SaveFile("Helpers.bc");

    CodeBytes answer;
    answer.Op(Opcode::kBegin, {0, 0});
    answer.Op(Opcode::kCall, {kFirstExternal, 0});
    answer.Op(Opcode::kEnd);
    answer.Op(Opcode::kEof);
    file = MakeModule(answer);
    AppendString(file, "helper");
    AddImport(file, "Helpers");
    ExportFunction(file, "answer", 0);
    SaveFile("Library.bc");

    CodeBytes caller;
    caller.Op(Opcode::kBegin, {2, 0});
    caller.Op(Opcode::kLine, {24});
    const auto call_offset = caller.View().size();
    caller.Op(Opcode::kCall, {kFirstExternal, 0});
    caller.Op(Opcode::kEnd);
    caller.Op(Opcode::kEof);
    file = MakeModule(caller);
    AppendString(file, target);
    AddImport(file, "Library");
    return call_offset;
  }
};

class ValidBytecodeTest : public BytecodeExecutionTest {
 protected:
  void ExpectVmSuccess(std::string_view name, std::string_view expected_stdout = {}) const {
    ExpectVmExit(SaveFile(name), 0, "", expected_stdout);
  }
};

TEST_F(ValidBytecodeTest, BackwardJumpToLineRepeatsTheLoop) {
  // Count down the seed's 42 before passing it to write.
  const auto loop = Offset(Opcode::kCall);
  CodeBytes body;
  body.Op(Opcode::kLine, {2});
  body.Op(Opcode::kLine, {3});
  body.Op(Opcode::kConst, {1});
  body.Op(Opcode::kSub);
  body.Op(Opcode::kDup);
  body.Op(Opcode::kCjmpNz, {static_cast<std::int32_t>(loop)});
  file.code.insert(file.code.begin() + loop, body.View().begin(), body.View().end());

  ExpectVmSuccess("Loop.bc", "0\n");
}

TEST_F(ValidBytecodeTest, InitializesSharedDependencyOnceBeforeItsImporters) {
  const auto main = file;
  const auto value_offset = Offset(Opcode::kConst) + 1;
  WriteInt32(value_offset, 10);
  SaveFile("Shared.bc");

  AddImport(file, "Shared");
  WriteInt32(value_offset, 20);
  SaveFile("Left.bc");
  WriteInt32(value_offset, 30);
  SaveFile("Right.bc");

  file = main;
  AddImport(file, "Left");
  AddImport(file, "Right");
  ExpectVmSuccess("Main.bc", "10\n20\n30\n42\n");
}

TEST_F(ValidBytecodeTest, NonzeroModuleResultIsSuccessful) {
  const auto call = Offset(Opcode::kCall);
  const auto end = Offset(Opcode::kEnd);
  file.code.erase(file.code.begin() + call, file.code.begin() + end);

  ExpectVmSuccess("Value.bc");
}

TEST_F(ValidBytecodeTest, DirectImportCanCallItsOwnDependency) {
  SetUpImportChain("answer");
  ExpectVmSuccess("AllowedImport.bc");
}

class InvalidBytecodeTest : public BytecodeExecutionTest {
 protected:
  void ExpectVmRejection(std::string_view name, std::string diagnostic) const {
    const auto path = SaveFile(name);
    ExpectVmExit(path, 1, diagnostic + "\n");
  }
};

TEST_F(InvalidBytecodeTest, TruncatedConst) {
  const auto constant = Offset(Opcode::kConst);
  // The final EOF is the only byte available for the four-byte operand.
  file.code.resize(constant + 1);
  file.code.push_back(static_cast<std::byte>(Opcode::kEof));

  ExpectVmRejection(
      "TruncatedConst.bc",
      std::format("At TruncatedConst.bc 0x{:08x}, in TruncatedConst.__entry_point\nBytecode error: truncated operand",
                  constant));
}

TEST_F(InvalidBytecodeTest, InstructionBetweenFunctions) {
  const auto stray_offset = Offset(Opcode::kEof);
  CodeBytes tail;
  tail.Op(Opcode::kConst, {42});
  tail.Op(Opcode::kBegin, {0, 0});
  tail.Op(Opcode::kConst, {0});
  tail.Op(Opcode::kEnd);
  file.code.insert(file.code.begin() + stray_offset, tail.View().begin(), tail.View().end());

  ExpectVmRejection(
      "BetweenFunctions.bc",
      std::format("At BetweenFunctions.bc 0x{:08x}\nTranslation error: CONST outside a function", stray_offset));
}

TEST_F(InvalidBytecodeTest, InvalidJumpReportsTheBranchEvenWhenResolvedAtEnd) {
  CodeBytes code;
  code.Op(Opcode::kBegin, {2, 0});
  code.Op(Opcode::kLine, {3});
  code.Op(Opcode::kCjmpZ, {20});  // Inside the operand of LINE at offset 19.
  code.Op(Opcode::kLine, {7});
  code.Op(Opcode::kEnd);
  code.Op(Opcode::kEof);
  file = MakeModule(code);

  const auto path = SaveFile("BadJump.bc");
  std::ofstream(path.parent_path() / "BadJump.lama") << "\n\nif x then\n";
  ExpectVmExit(path, 1,
               "At .*/BadJump.lama:3, in BadJump.__entry_point\n"
               "At distribution-bytecode offset 0x0000000e\nAt executable bytecode offset 0x00000009\n"
               "Translation error: invalid jump target 0x00000014\n\n"
               "While decoding BadJump.__entry_point at .*/BadJump.lama:7\n"
               "  At distribution-bytecode offset 0x00000018\n",
               {}, true);
}

TEST_F(InvalidBytecodeTest, MalformedBeginDoesNotInheritPreviousLine) {
  const auto begin = Offset(Opcode::kEof);
  CodeBytes body;
  body.Op(Opcode::kBegin, {0, -1});
  file.code.insert(file.code.begin() + begin, body.View().begin(), body.View().end());

  ExpectVmRejection("MalformedBegin.bc",
                    std::format("At MalformedBegin.bc 0x{:08x}\nBytecode error: negative local_count: -1", begin));
}

TEST_F(InvalidBytecodeTest, DistinguishesTrailingBytesFromEofInsideFunction) {
  const auto eof = Offset(Opcode::kEof);
  file.code.push_back(static_cast<std::byte>(Opcode::kEof));

  ExpectVmRejection("TrailingBytes.bc",
                    std::format("At TrailingBytes.bc 0x{:08x}\nBytecode error: bytes after EOF", eof));

  file.code.pop_back();
  const auto end = Offset(Opcode::kEnd);
  file.code.erase(file.code.begin() + end);

  ExpectVmRejection(
      "MissingEnd.bc",
      std::format("At MissingEnd.bc 0x{:08x}, in MissingEnd.__entry_point\nTranslation error: EOF inside a function",
                  end));
}

TEST_F(InvalidBytecodeTest, LocalCallIntoBeginOperand) {
  const auto call = Offset(Opcode::kCall);
  const auto callee = static_cast<std::int32_t>(Offset(Opcode::kEof));
  WriteInt32(call + 1, callee + 1);  // Point at the callee's first operand.
  CodeBytes body;
  body.Op(Opcode::kBegin, {1, 0});
  body.Op(Opcode::kLine, {11});
  body.Op(Opcode::kConst, {0});
  body.Op(Opcode::kEnd);
  file.code.insert(file.code.begin() + callee, body.View().begin(), body.View().end());

  const auto path = SaveFile("BadLocalCall.bc");
  std::ofstream(path.parent_path() / "BadLocalCall.lama") << "write(42)\n";
  ExpectVmExit(path, 1,
               std::format("At .*/BadLocalCall.lama:1, in BadLocalCall.__entry_point\n"
                           "At distribution-bytecode offset 0x{:08x}\nAt executable bytecode offset 0x0000000e\n"
                           "Linking error: local CALL target 0x{:08x} is not a function entry\n",
                           call, callee + 1),
               {}, true);
}

TEST_F(InvalidBytecodeTest, ExportOfConst) {
  const auto constant = static_cast<std::int32_t>(Offset(Opcode::kConst));
  ExportFunction(file, "answer", constant);

  ExpectVmRejection("BadExport.bc", std::format("At BadExport.bc 0x{:08x}\nAt file offset 0x0000002d\nLinking error: "
                                                "exported function 'answer' is not at a function entry",
                                                constant));
}

TEST_F(InvalidBytecodeTest, TransitiveImportDoesNotExposeItsExports) {
  const auto call_offset = SetUpImportChain("helper");
  const auto hidden = SaveFile("HiddenImport.bc");
  ExpectVmExit(hidden, 1,
               std::format("At HiddenImport.bc 0x{:08x}, in HiddenImport.__entry_point\n"
                           "Linking error: unknown external function 'helper'\n",
                           call_offset));
  ExpectVmExit(hidden, 1,
               std::format("At .*/HiddenImport.bc 0x{0:08x}, in HiddenImport.__entry_point\n"
                           "Linking error: unknown external function 'helper'\n\n"
                           "While translating HiddenImport.__entry_point at .*/HiddenImport.bc 0x{0:08x}\n"
                           "While decoding HiddenImport.__entry_point at .*/HiddenImport.bc 0x{0:08x}\n",
                           call_offset),
               {}, true);
}

TEST_F(InvalidBytecodeTest, WrongArityIsReportedBeforeExecution) {
  const auto end = Offset(Opcode::kEnd);
  // Keep the seed's write(42) before the malformed CALL.
  CodeBytes tail;
  tail.Op(Opcode::kLine, {27});
  const auto call = end + tail.View().size();
  const auto callee = static_cast<std::int32_t>(call + 10);  // CALL (9) + END (1).
  tail.Op(Opcode::kCall, {callee, 1});
  tail.Op(Opcode::kEnd);
  tail.Op(Opcode::kBegin, {0, 0});
  const auto body = end + tail.View().size();
  tail.Op(Opcode::kConst, {0});
  tail.Op(Opcode::kEnd);
  tail.Op(Opcode::kEof);
  file.code.resize(end);
  file.code.insert(file.code.end(), tail.View().begin(), tail.View().end());

  const auto expect_wrong_arity = [&](std::string_view module, std::string_view target_location) {
    ExpectVmRejection(
        std::format("{}.bc", module),
        std::format(
            "At {0}.bc 0x{1:08x}, in {0}.__entry_point\nAt executable bytecode offset 0x00000017\nVerification error: "
            "CALL to function at bytecode offset 0x{2:08x} in module '{3}' has the wrong argument count "
            "\\(expected 0, got 1\\)",
            module, call, callee, target_location));
  };
  expect_wrong_arity("WrongArityNoLine", "WrongArityNoLine");

  CodeBytes lines;
  lines.Op(Opcode::kLine, {41});
  lines.Op(Opcode::kLine, {42});
  file.code.insert(file.code.begin() + body, lines.View().begin(), lines.View().end());
  expect_wrong_arity("WrongArity", "WrongArity:41");
}

TEST_F(InvalidBytecodeTest, CannotOverwriteTheClosureFunctionId) {
  CodeBytes code;
  code.Op(Opcode::kBegin, {2, 0});
  code.Op(Opcode::kClosure, {0, 0});
  code.Op(Opcode::kConst, {0});
  code.Op(Opcode::kConst, {42});
  code.Op(Opcode::kSta);
  code.Op(Opcode::kEnd);
  code.Op(Opcode::kEof);
  file = MakeModule(code);

  ExpectVmRejection("Locked.bc",
                    "At Locked.bc 0x0000001c, during execution of Locked.__entry_point\n"
                    "At executable bytecode offset 0x0000001c\nRuntime error: cannot overwrite closure field 0");
}

TEST_F(InvalidBytecodeTest, EntryArityReportsEntrySource) {
  SaveFile("Library.bc");
  AddImport(file, "Library");
  WriteInt32(Offset(Opcode::kBegin) + 1, 1);

  ExpectVmRejection("BadEntry.bc",
                    "At BadEntry.bc 0x00000000, in BadEntry.__entry_point\nAt executable bytecode offset "
                    "0x00000000\nVerification error: "
                    "entry function has the wrong argument count \\(expected 1, got 2\\)");
}

TEST_F(InvalidBytecodeTest, NativeCallArityNamesTarget) {
  SaveFile("Library.bc");
  AddImport(file, "Library");
  const auto call = Offset(Opcode::kCall);
  WriteInt32(call + 1 + sizeof(std::int32_t), 0);

  const auto path = SaveFile("Bad.bc");
  std::ofstream(path.parent_path() / "Bad.lama") << "write(42)\n";
  const std::string reason =
      "Verification error: CALL to 'Std\\.write' has the wrong argument count \\(expected 1, got 0\\)\n";
  ExpectVmExit(path, 1, "At Bad.lama:1, in Bad.__entry_point\n" + reason);
  ExpectVmExit(path, 1,
               std::format("At .*/Bad.lama:1, in Bad.__entry_point\nAt distribution-bytecode offset 0x{:08x}\n"
                           "At executable bytecode offset 0x0000000e\n{}\nWhile publishing\n",
                           call, reason),
               {}, true);
}

TEST_F(InvalidBytecodeTest, RejectsPrintfWithoutAFormatBeforeExecution) {
  const auto call = Offset(Opcode::kCall);
  WriteInt32(call + 1, -1 - AppendString(file, "printf"));
  WriteInt32(call + 1 + sizeof(std::int32_t), 0);
  ExpectVmRejection("NoFormat.bc",
                    std::format("At NoFormat.bc 0x{:08x}, in NoFormat.__entry_point\n"
                                "At executable bytecode offset 0x0000000e\n"
                                "Verification error: CALL to 'Std\\.printf' has the wrong argument count "
                                "\\(expected at least 1, got 0\\)",
                                call));
}

TEST_F(InvalidBytecodeTest, RejectsNonStringPrintfFormat) {
  const auto call = Offset(Opcode::kCall);
  WriteInt32(call + 1, -1 - AppendString(file, "printf"));
  ExpectVmRejection(
      "BadPrintf.bc",
      std::format("At BadPrintf.bc 0x{:08x}, during execution of BadPrintf.__entry_point\n"
                  "At executable bytecode offset 0x0000000e\nRuntime error: printf requires a format string",
                  call));
}

TEST_F(InvalidBytecodeTest, ExportedCallArityIncludesNameAndTargetSource) {
  const auto call = Offset(Opcode::kCall);
  file.imports.at(0).name_offset = AppendString(file, "Library");  // Resolve the seed's write through Library.
  const auto path = SaveFile("BadExportCall.bc");

  CodeBytes code;
  code.Op(Opcode::kBegin, {0, 0});
  code.Op(Opcode::kLine, {41});
  code.Op(Opcode::kConst, {0});
  code.Op(Opcode::kEnd);
  code.Op(Opcode::kEof);
  auto library = MakeModule(code);
  ExportFunction(library, "write", 0);
  SaveBytecodeFile(path.parent_path() / "Library.bc", library);

  ExpectVmExit(path, 1,
               std::format("At BadExportCall.bc 0x{:08x}, in BadExportCall.__entry_point\nAt executable bytecode "
                           "offset 0x0000000e\nVerification error: "
                           "CALL to 'Library\\.write' at bytecode offset 0x00000000 in module 'Library:41' "
                           "has the wrong argument count \\(expected 0, got 1\\)\n",
                           call));
}

TEST_F(InvalidBytecodeTest, MissingImportNamesImporterAndFile) {
  file.imports.at(0).name_offset = AppendString(file, "Lib");

  ExpectVmRejection("MissingImport.bc",
                    "At .*/Lib.bc, imported by MissingImport\nLoading error: cannot open bytecode file for reading");
}

TEST_F(InvalidBytecodeTest, LoaderFailureNamesInputFile) {
  ++file.header.version;
  ExpectVmRejection(
      "BadHeader.bc",
      std::format("At .*/BadHeader.bc file offset 0x00000004\nBytecode error: unsupported bytecode version: {}",
                  file.header.version));
}

TEST_F(InvalidBytecodeTest, ReturnWithoutResult) {
  const auto constant = Offset(Opcode::kConst);
  file.code.erase(file.code.begin() + constant, file.code.begin() + Offset(Opcode::kEnd));

  ExpectVmRejection("EmptyReturn.bc",
                    std::format("At EmptyReturn.bc 0x{:08x}, during execution of EmptyReturn.__entry_point\nAt "
                                "executable bytecode offset 0x00000009\nRuntime error: "
                                "END requires exactly one temporary result",
                                constant));
}

TEST_F(InvalidBytecodeTest, CalleeWithoutLineReportsOnlyItsCodeOffset) {
  const auto call = Offset(Opcode::kCall);
  const auto callee = static_cast<std::int32_t>(Offset(Opcode::kEof));
  WriteInt32(call + 1, callee);

  CodeBytes body;
  body.Op(Opcode::kBegin, {1, 0});
  const auto end = callee + body.View().size();
  body.Op(Opcode::kEnd);
  file.code.insert(file.code.begin() + callee, body.View().begin(), body.View().end());

  ExpectVmRejection(
      "CalleeWithoutLine.bc",
      std::format("At CalleeWithoutLine.bc 0x{:08x}, during execution of CalleeWithoutLine.__entry_point\nAt "
                  "executable bytecode offset 0x00000009\nRuntime error: "
                  "END requires exactly one temporary result",
                  end));
}

TEST_F(InvalidBytecodeTest, LocalAllocationOverflowReportsCalleeLine) {
  const auto call = Offset(Opcode::kCall);
  const auto callee = static_cast<std::int32_t>(Offset(Opcode::kEof));
  WriteInt32(call + 1, callee);  // Reuse the seed's one-argument CALL.

  CodeBytes body;
  body.Op(Opcode::kBegin, {1, std::numeric_limits<std::int32_t>::max()});
  body.Op(Opcode::kLine, {41});
  body.Op(Opcode::kConst, {0});
  body.Op(Opcode::kEnd);
  file.code.insert(file.code.begin() + callee, body.View().begin(), body.View().end());

  ExpectVmRejection("LocalsOverflow.bc",
                    std::format("At LocalsOverflow.bc 0x{:08x}, during execution of LocalsOverflow.__entry_point\nAt "
                                "executable bytecode offset 0x00000000\nRuntime error: "
                                "value stack exhausted by local slots",
                                callee));
}

TEST(CliDiagnostics, HidesUnexpectedExceptionDetails) {
  const std::runtime_error error("unknown FunctionId 42 at IP 200");
  EXPECT_EQ(diagnostics::FormatCliError(&error, "Main.bc", false), "At Main.bc\nInternal error: unexpected failure");
  EXPECT_EQ(diagnostics::FormatCliError(nullptr, "Main.bc", false), "At Main.bc\nInternal error: unexpected failure");
  EXPECT_EQ(diagnostics::FormatCliError(&error, "Main.bc", true),
            "At Main.bc\nInternal error: unknown FunctionId 42 at IP 200");
}

}  // namespace
}  // namespace lama
