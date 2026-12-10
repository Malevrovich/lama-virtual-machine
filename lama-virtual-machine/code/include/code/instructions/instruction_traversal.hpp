#pragma once

#include <concepts>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "code/identifiers.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/operations/operation_registry.hpp"
#include "code/storage/code_store.hpp"

namespace lama::code {

/// @brief An opcode and its operand bytes, with offsets relative to the function body.
struct InstructionView {
  OpId operation;
  std::span<const std::byte> operands;
  std::size_t offset;
  std::size_t next_offset;
};

/// @brief Receives complete instructions. A visitor can also define Finish() for end-of-body checks.
template <typename Visitor>
concept InstructionVisitor = requires(Visitor& visitor, const InstructionView& instruction) {
  { visitor.Visit(instruction) } -> std::same_as<void>;
};

/// @brief Adapts a callback into a visitor for the selected operation types.
template <typename... Operations, typename Callback>
auto OnInstructions(Callback callback);

/// @brief Delivers each instruction to the visitors in order, then calls their optional Finish() hooks.
/// Finish() runs after a successful instruction walk, including for an empty body.
/// With CheckEncoding disabled, the body must already have been checked against the same registry.
template <bool CheckEncoding, InstructionVisitor... Visitors>
void VisitInstructions(std::span<const std::byte> body, const OperationRegistry& operations, FunctionId owner,
                       Visitors&&... visitors);

/// @brief Visits a verified body placed in the code store.
template <InstructionVisitor... Visitors>
void VisitInstructions(const CodeStore& code, const FunctionCode& function, Visitors&&... visitors);

namespace detail {

[[noreturn]] void FailFunctionBodyAt(FunctionId owner, std::size_t offset, std::string_view reason);

OpId ReadInstructionOpcode(std::span<const std::byte> body, const OperationRegistry& operations, FunctionId owner,
                           std::size_t& next_offset);

template <typename Callback, typename... Operations>
struct FilteredInstructionVisitor {
  Callback callback;

  void Visit(const InstructionView& instruction);
};

template <typename Callback, typename... Operations>
void FilteredInstructionVisitor<Callback, Operations...>::Visit(const InstructionView& instruction) {
  if (((instruction.operation == Operations::id) || ...)) callback(instruction);
}

template <InstructionVisitor Visitor>
void FinishVisitor(Visitor& visitor) {
  if constexpr (requires { visitor.Finish(); }) visitor.Finish();
}

}  // namespace detail

template <typename... Operations, typename Callback>
auto OnInstructions(Callback callback) {
  return detail::FilteredInstructionVisitor<Callback, Operations...>{std::move(callback)};
}

template <bool CheckEncoding, InstructionVisitor... Visitors>
void VisitInstructions(std::span<const std::byte> body, const OperationRegistry& operations, FunctionId owner,
                       Visitors&&... visitors) {
  std::size_t next_offset = 0;
  while (next_offset < body.size()) {
    const auto offset = next_offset;
    const auto operation = CheckEncoding ? detail::ReadInstructionOpcode(body, operations, owner, next_offset)
                                         : detail::DecodeOpcode(body, next_offset);
    const auto operands_begin = next_offset;
    const auto& description = operations.GetDescription(operation);
    for (const auto kind : description.operands) {
      const auto size = detail::OperandSize(kind);
      if constexpr (CheckEncoding) {
        if (size > body.size() - next_offset)
          detail::FailFunctionBodyAt(owner, offset, "truncated operands for " + description.mnemonic);
      }
      next_offset += size;
    }
    const InstructionView instruction{operation, body.subspan(operands_begin, next_offset - operands_begin), offset,
                                      next_offset};
    (visitors.Visit(instruction), ...);
  }
  (detail::FinishVisitor(visitors), ...);
}

template <InstructionVisitor... Visitors>
void VisitInstructions(const CodeStore& code, const FunctionCode& function, Visitors&&... visitors) {
  const auto body = code.Bytes().subspan(function.entry_ip.value, function.byte_size);
  VisitInstructions<false>(body, code.Operations(), function.owner, visitors...);
}

}  // namespace lama::code
