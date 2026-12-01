#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "execution/code/code_store.hpp"
#include "execution/code/function_table.hpp"
#include "execution/identifiers.hpp"
#include "execution/operations/operation_registry.hpp"
#include "execution/value.hpp"

namespace lama::execution {

/// @brief Fixed capacities allocated before execution; value_stack_capacity includes locals and arguments.
struct VmLimits {
  std::size_t code_capacity;
  std::size_t value_stack_capacity;
  std::size_t activation_stack_capacity;
};

/**
 * @brief An active bytecode invocation, independent of later publications of the function.
 *
 * Temporary values occupy [sp, base); slots occupy [base, restore_sp).
 * return_ip is absent for the host's root invocation.
 */
struct Activation {
  CodeIndex body_entry_ip;
  std::optional<CodeIndex> return_ip;
  StackIndex base;
  StackIndex restore_sp;
};

/**
 * @brief Iterative executor of the internal byte stream, independent of the distribution format.
 *
 * Values grow toward lower addresses from @ref lama::execution::Vm::StackOrigin; globals follow that origin.
 * Storage includes one reserved word below the usable stack for future GC publication.
 * Ordinary instruction execution neither allocates temporary containers nor grows the stacks.
 * The VM currently supports root execution; bytecode and native calls are subsequent stages.
 * A VM is neither copied nor moved; body builders refer to its operation registry.
 */
class Vm {
 public:
  /// @brief Allocates storage and installs the catalog through @ref lama::execution::RegisterCoreOperations.
  /// @throws std::length_error If the storage size overflows or exceeds container limits.
  /// @throws std::bad_alloc If storage allocation fails.
  explicit Vm(VmLimits limits, std::uint32_t global_count = 0);

  Vm(const Vm&) = delete;
  Vm& operator=(const Vm&) = delete;

  OperationRegistry& Operations() noexcept { return operations_; }
  const OperationRegistry& Operations() const noexcept { return operations_; }
  FunctionTable& Functions() noexcept { return functions_; }
  const FunctionTable& Functions() const noexcept { return functions_; }
  CodeStore& Code() noexcept { return code_; }
  const CodeStore& Code() const noexcept { return code_; }

  /**
   * @brief Executes a published function as a module entry, returning its tagged result.
   *
   * The host supplies no arguments, even if BEGIN declares them. This entry path does
   * not establish the arity rules for future ordinary calls. Entry must start with BEGIN.
   * The body must be built by @ref lama::execution::FunctionBody and end with a separate
   * @ref lama::execution::core::End instruction. Its boundary is checked before execution.
   * Opcode fetching and handler dispatch trust the builder and decoder, without repeated
   * bounds or ID checks. Handlers must consume exactly their declared operands.
   * On success or execution failure, frames are cleared and sp is restored to the origin.
   * @throws std::logic_error For a recursive host entry or an unpublished function.
   * @throws std::out_of_range For an unknown function.
   * @throws std::length_error If there is no room for the root frame.
   * @throws std::runtime_error With the function, raw IP and nearest preceding source position on execution errors.
   */
  Value RunModule(FunctionId entry);

  /// @brief Reads an internal operand and advances IP, bounded by the current code version.
  /// @throws std::out_of_range If the complete operand does not fit in the body.
  std::uint8_t TakeU8();
  std::int8_t TakeI8();
  std::int32_t TakeI32();
  std::uint32_t TakeU32();

  /// @brief Pushes a temporary value, checking capacity before writing.
  void Push(Value value);
  /// @brief Pops only a temporary value; frame slots cannot be popped as operands.
  Value Pop();
  /// @brief Initializes local slots to @ref lama::execution::BoxInteger (0), only at the frame's entry instruction.
  void Begin(std::uint32_t local_count);
  /// @brief Returns from the root frame, which must contain exactly one temporary result.
  void Return();

  /// @brief Read-only storage inspection; temporaries start at @ref lama::execution::Vm::StackPointer and end at base.
  std::span<const Value> Values() const noexcept { return words_; }
  std::span<const Activation> Activations() const noexcept { return frames_; }
  StackIndex StackPointer() const noexcept { return sp_; }
  StackIndex StackOrigin() const noexcept { return origin_; }

 private:
  void CheckTermination(const FunctionCode& body) const;
  void EnterFunction();
  const Activation& CurrentFrame() const;
  std::span<const std::byte> RemainingCode() const;
  std::span<const std::byte> TakeBytes(std::size_t count);
  OpId TakeOpcode();
  std::string DescribeError(FunctionId function, CodeIndex entry, const char* message) const;
  void ResetExecution() noexcept;

  OperationRegistry operations_;
  FunctionTable functions_;
  CodeStore code_;
  std::vector<Value> words_;
  std::vector<Activation> frames_;
  std::size_t frame_capacity_;
  StackIndex origin_;
  StackIndex sp_;
  CodeIndex ip_;
  CodeIndex body_end_;
  Value result_{BoxInteger(0)};
};

}  // namespace lama::execution
