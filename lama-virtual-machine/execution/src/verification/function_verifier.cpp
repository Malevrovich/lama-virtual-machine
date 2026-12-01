#include "execution/verification/function_verifier.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

#include "code/instruction_encoding.hpp"
#include "execution/operations/core_operations.hpp"
#include "execution/operations/operation_registry.hpp"

namespace lama::execution {
namespace {

[[noreturn]] void Fail(FunctionId owner, std::size_t offset, std::string_view reason) {
  throw std::invalid_argument("FunctionId " + std::to_string(owner.value) + " at body offset " +
                              std::to_string(offset) + ": " + std::string(reason));
}

}  // namespace

void VerifyFunctionBody(std::span<const std::byte> code, const OperationRegistry& operations, FunctionId owner) {
  if (code.empty()) Fail(owner, 0, "empty function body");

  std::size_t cursor = 0;
  std::size_t last_offset = 0;
  OpId last_operation;
  while (cursor < code.size()) {
    last_offset = cursor;
    try {
      const auto operation = detail::ReadOpcode(code, cursor);
      if (last_offset == 0 && operation != core::kBegin) Fail(owner, 0, "function must start with BEGIN");
      if (last_offset != 0 && operation == core::kBegin) Fail(owner, last_offset, "BEGIN is only valid at entry");

      const auto& description = operations.GetDescription(operation);
      for (const auto kind : description.operands) {
        const auto size = detail::OperandSize(kind);
        if (size > code.size() - cursor) Fail(owner, last_offset, "truncated operands for " + description.mnemonic);
        cursor += size;
      }
      if (operation == core::kEnd && cursor != code.size())
        Fail(owner, last_offset, "END must be the final instruction");
      last_operation = operation;
    } catch (const std::out_of_range& error) {
      Fail(owner, last_offset, error.what());
    }
  }
  if (last_operation != core::kEnd) Fail(owner, last_offset, "function must end with END");
}

}  // namespace lama::execution
