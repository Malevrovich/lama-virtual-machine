#include "execution/verification/function_verifier.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>

#include "code/function_diagnostics.hpp"
#include "code/instruction_encoding.hpp"
#include "execution/code/code_store.hpp"
#include "execution/code/function_table.hpp"
#include "execution/code/function_traversal.hpp"
#include "execution/operations/core_operations.hpp"
#include "execution/operations/operation_registry.hpp"

namespace lama::execution {
namespace {

[[noreturn]] void Fail(FunctionId owner, std::size_t offset, std::string_view reason) {
  throw std::invalid_argument("FunctionId " + std::to_string(owner.value) + " at body offset " +
                              std::to_string(offset) + ": " + std::string(reason));
}

void CheckCallArity(const CodeStore& code, const FunctionTable& functions, const FunctionCode& caller,
                    std::size_t cursor, FunctionId target, std::uint32_t argument_count) {
  const auto& record = functions.GetUnsafe(target).target;
  std::uint32_t expected;
  if (const auto* native = std::get_if<NativeFunction>(&record)) {
    expected = native->argument_count;
  } else {
    const auto entry = functions.GetEntryUnsafe(target);
    expected = code.GetFunctionCode(entry).argument_count;
  }
  if (argument_count != expected) {
    detail::FailFunctionAt(code, caller, cursor,
                           "arity mismatch for FunctionId " + std::to_string(target.value) + ": expected " +
                               std::to_string(expected) + ", got " + std::to_string(argument_count));
  }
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

}  // namespace lama::execution
