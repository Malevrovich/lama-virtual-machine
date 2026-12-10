#include "code/verification/function_verifier.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>

#include "diagnostics/program_error.hpp"
#include "code/storage/code_store.hpp"
#include "code/functions/function_table.hpp"
#include "code/functions/function_traversal.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/operations/core/control_flow.hpp"
#include "code/operations/operation_registry.hpp"
#include "verification/function_diagnostics.hpp"

namespace lama::code {
namespace {

[[noreturn]] void Fail(FunctionId owner, std::size_t offset, std::string_view reason) {
  throw std::invalid_argument("FunctionId " + std::to_string(owner.value) + " at body offset " +
                              std::to_string(offset) + ": " + std::string(reason));
}

void CheckCallArity(const CodeStore& code, const FunctionTable& functions, const FunctionCode& caller,
                    std::size_t cursor, FunctionId target, std::uint32_t argument_count) {
  const auto& record = functions.GetUnsafe(target).target;
  const auto* native = std::get_if<NativeFunction>(&record);
  const auto* callee = native ? nullptr : &code.GetFunctionCode(functions.GetEntryUnsafe(target));
  const auto expected = native ? native->argument_count : callee->argument_count;
  if (argument_count == expected) return;

  std::string description;
  if (const auto name = functions.GetDiagnosticName(target); !name.empty()) {
    description = std::format("'{}'", name);
  }
  if (callee) {
    if (const auto source = code.GetSourcePositionBefore(callee->entry_ip, callee->entry_ip)) {
      if (description.empty()) description = "function";
      description += std::format(" at bytecode offset 0x{:08x} in {}", source->byte_offset,
                                 diagnostics::DescribeModule(source->module, source->line));
    }
  }
  if (description.empty()) description = native ? "a native function" : "a bytecode function";
  const auto message = std::format("CALL to {} has the wrong argument count (expected {}, got {})", description,
                                   expected, argument_count);
  const CodeIndex position{caller.entry_ip.value + static_cast<std::uint32_t>(cursor)};
  if (const auto source = code.GetSourcePositionBefore(caller.entry_ip, position)) {
    throw diagnostics::ProgramError(message, ToDiagnosticLocation(*source));
  }
  detail::FailFunctionAt(code, caller, cursor, message);
}

}  // namespace

void VerifyFunctionBodyStructure(std::span<const std::byte> code, const OperationRegistry& operations,
                                 FunctionId owner) {
  if (code.empty()) Fail(owner, 0, "empty function body");

  std::size_t cursor = 0;
  std::size_t last_offset = 0;
  while (cursor < code.size()) {
    last_offset = cursor;
    try {
      const auto operation = detail::ReadOpcode(code, cursor, operations);
      if (last_offset == 0 && operation != core::Begin::id) Fail(owner, 0, "function must start with BEGIN");
      if (last_offset != 0 && operation == core::Begin::id) Fail(owner, last_offset, "BEGIN is only valid at entry");
      if (operation == core::Eof::id) Fail(owner, last_offset, "EOF is reserved for the host continuation");

      const auto& description = operations.GetDescription(operation);
      for (const auto kind : description.operands) {
        const auto size = detail::OperandSize(kind);
        if (size > code.size() - cursor) Fail(owner, last_offset, "truncated operands for " + description.mnemonic);
        cursor += size;
      }
      if (operation == core::End::id) {
        if (cursor != code.size()) Fail(owner, last_offset, "END must be the final instruction");
        return;
      }
    } catch (const std::out_of_range& error) {
      Fail(owner, last_offset, error.what());
    }
  }
  Fail(owner, last_offset, "function must end with END");
}

void VerifyFunctionCalls(const CodeStore& code, const FunctionTable& functions, FunctionId start,
                         std::span<std::uint8_t> verified) {
  try {
    WalkReachableFunctions(code, functions, start, verified, [&](const FunctionCode& caller) {
      const auto body = code.Bytes().subspan(caller.entry_ip.value, caller.byte_size);
      std::size_t cursor = 0;
      while (cursor < body.size()) {
        const auto operation = detail::DecodeOpcode(body, cursor);
        const auto operands_begin = cursor;
        for (const auto kind : code.Operations().GetDescription(operation).operands)
          cursor += detail::OperandSize(kind);
        if (operation != core::Call::id) continue;

        const FunctionId target{detail::ReadU32(body, operands_begin)};
        const auto argument_count = detail::ReadU32(body, operands_begin + sizeof(std::uint32_t));
        CheckCallArity(code, functions, caller, cursor, target, argument_count);
      }
    });
  } catch (...) {
    std::fill(verified.begin(), verified.end(), 0);
    throw;
  }
}

}  // namespace lama::code
