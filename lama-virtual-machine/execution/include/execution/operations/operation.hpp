#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "execution/identifiers.hpp"

namespace lama::execution {

class Vm;

/**
 * @brief Internal operand formats in encoded order; unrelated to the distribution format.
 *
 * kFunctionId and kCodeIndex encode the corresponding strong types as u32.
 * kU8/kU32 also serve as frame-slot offsets and counts. Multi-byte operands use native byte order.
 */
enum class OperandKind { kI8, kI32, kU8, kU32, kFunctionId, kCodeIndex };

/**
 * @brief Number of values: a fixed count plus the value of an optional unsigned operand.
 *
 * Without count_operand_index, the count is simply fixed_count. Otherwise, add the
 * value of that instruction operand. count_operand_index is a zero-based index in
 * @ref lama::execution::OperationDesc::operands, not a byte offset.
 *
 * @code
 * // CALL function_id 3: operand 0 is the target, operand 1 is the argument count.
 * StackCount arguments{.fixed_count = 0, .count_operand_index = 1};
 * // For this instruction, the count is 0 + 3 = 3 values.
 * @endcode
 *
 * Counts are evaluated by analysis before the instruction; adding the operand must
 * use checked arithmetic.
 */
struct StackCount {
  std::uint32_t fixed_count{};
  std::optional<std::size_t> count_operand_index;
  bool operator==(const StackCount&) const = default;
};

/**
 * @brief Effect on the current frame's temporary values, excluding arguments and locals.
 *
 * required is the minimum input depth, including values inspected without removal.
 * popped and pushed describe replacement of the stack suffix. For DUP these are
 * 1, 0, 1 respectively. Calls describe their effect as seen by the caller after return.
 */
struct StackEffect {
  StackCount required;
  StackCount popped;
  StackCount pushed;
  bool operator==(const StackEffect&) const = default;
};

/**
 * @brief Owned description shared by the executor and future analysis passes.
 *
 * The registrant is responsible for matching operand formats and the stack effect
 * to the handler's semantics.
 */
struct OperationDesc {
  std::string mnemonic;
  std::vector<OperandKind> operands;
  StackEffect stack;
};

/**
 * @brief Executes one operation in the iterative dispatch loop.
 *
 * On entry, @ref lama::execution::Vm has already consumed the complete internal opcode;
 * its instruction pointer addresses the first operand. The handler consumes operands in
 * the format described by @ref lama::execution::OperationDesc and updates VM state.
 * The supplied @ref lama::execution::OpId identifies the operation being executed;
 * a handler that needs its description can look it up on demand.
 * The handler must consume exactly its declared operands, without reading the next opcode;
 * trusted internal opcode fetching and unchecked handler dispatch rely on this contract.
 * The handler returns to the dispatch loop, including after calls and returns; it must
 * not recursively execute bytecode. Exceptions propagate to the VM's diagnostic boundary.
 */
using OperationHandler = void (*)(Vm&, OpId);

}  // namespace lama::execution
