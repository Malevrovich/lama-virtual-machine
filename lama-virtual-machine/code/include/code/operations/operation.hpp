#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "code/identifiers.hpp"

namespace lama::execution {

class Vm;

}  // namespace lama::execution

namespace lama::code {

/// @brief Internal operand formats in encoded order; unrelated to the distribution format.
///
/// kFunctionId encodes a function ID as u32. kCodeIndex encodes a local jump target as u32,
/// relative to the function body until placement, then absolute within the shared code array.
/// kStringLiteral holds a borrowed pointer to a NUL-terminated literal in this process.
/// kU8/kU32 also serve as frame-slot offsets and counts. Multi-byte operands use native byte order.
enum class OperandKind { kI8, kI32, kU8, kU32, kFunctionId, kCodeIndex, kStringLiteral };

/// @brief Number of values: a fixed count plus the value of an optional unsigned operand.
///
/// count_operand_index is a zero-based index in @ref lama::code::OperationDesc::operands.
///
/// Counts are evaluated by analysis before the instruction; adding the operand must
/// use checked arithmetic.
struct StackCount {
  std::uint32_t fixed_count{};
  std::optional<std::size_t> count_operand_index;
  bool operator==(const StackCount&) const = default;
};

/// @brief Effect on the current frame's temporary values, excluding arguments and locals.
///
/// required is the minimum input depth, including values inspected without removal.
/// popped and pushed describe replacement of the stack suffix. For DUP these are
/// 1, 0, 1 respectively. Calls describe their effect as seen by the caller after return.
struct StackEffect {
  StackCount required;
  StackCount popped;
  StackCount pushed;
  bool operator==(const StackEffect&) const = default;
};

struct OperationDesc {
  std::string mnemonic;
  std::vector<OperandKind> operands;
  StackEffect stack;
};

/// @brief Executes one operation in the iterative dispatch loop.
///
/// On entry, @ref lama::execution::Vm points just past the opcode. The handler must consume exactly
/// the operands declared in @ref lama::code::OperationDesc so dispatch can read the next opcode.
/// The handler must not recursively execute bytecode.
using OperationHandler = void (*)(execution::Vm&, OpId);

}  // namespace lama::code
