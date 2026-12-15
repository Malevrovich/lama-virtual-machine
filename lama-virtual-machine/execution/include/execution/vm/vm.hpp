#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <tuple>
#include <vector>

#include "code/functions/function_table.hpp"
#include "code/identifiers.hpp"
#include "code/operations/operands.hpp"
#include "code/operations/operation_registry.hpp"
#include "code/program_context.hpp"
#include "code/storage/capture_plan_pool.hpp"
#include "code/storage/code_store.hpp"
#include "code/storage/literal_pool.hpp"
#include "diagnostics/error.hpp"
#include "execution/values/global_variables.hpp"
#include "execution/values/operand_stack.hpp"
#include "execution/values/value_storage.hpp"
#include "execution/vm/activation_stack.hpp"
#include "runtime/native_global.hpp"
#include "runtime/native_scratch.hpp"
#include "runtime/runtime_context.hpp"
#include "runtime/value.hpp"

namespace lama::execution {

/// @brief Fixed storage limits for one VM, shared by all loaded modules.
struct VmLimits {
  /// @brief Bytes of executable code across all versions, including the two-byte host EOF.
  std::size_t code_capacity;
  /// @brief Bytecode versions kept for the VM lifetime. Each new body uses one slot. Native targets use none.
  std::size_t code_version_capacity;
  /// @brief Live value slots across all calls, including arguments, locals, closures and temporary operands.
  std::size_t value_stack_capacity;
  /// @brief Simultaneous bytecode frames, including the root. This bounds call depth independently of value slots.
  std::size_t activation_stack_capacity;
  /// @brief Distinct function IDs, including native functions. Replacing a target reuses its ID.
  std::size_t function_capacity;
  /// @brief Global variable slots shared by bytecode modules. Native globals occupy separate runtime cells.
  std::uint32_t global_capacity{};
  /// @brief String table entries across modules, including names and duplicates. Each entry consumes one slot.
  std::uint32_t literal_capacity{};
  /// @brief Scratch words for one closure, one for its function ID and one per capture. Zero disables creation.
  std::uint32_t closure_buffer_capacity{};
};

/// @brief A checked module entry and whether its root frame needs the two main argument slots.
struct ModuleEntry {
  code::CodeIndex ip;
  bool has_arguments;
};

/// @brief Iterative executor of the internal byte stream, independent of the distribution format.
///
/// Values grow toward lower addresses from @ref lama::execution::OperandStack::Origin; globals follow that origin.
/// Storage includes one reserved word below the usable stack for GC publication.
/// Ordinary instruction execution neither allocates temporary containers nor grows the stacks.
class Vm {
 public:
  /// @brief Allocates function, code, literal, closure buffer, value and activation storage.
  /// Program arguments must remain valid until the first module starts. Native globals must outlive the VM.
  /// @throws lama::diagnostics::Error For invalid capacities or overflow in the storage size.
  /// @throws std::length_error If a container cannot hold the requested number of elements.
  explicit Vm(VmLimits limits, std::span<char*> arguments = {},
              std::span<const runtime::NativeGlobal> native_globals = {});

  Vm(const Vm&) = delete;
  Vm& operator=(const Vm&) = delete;

  code::OperationRegistry& Operations() noexcept { return operations_; }
  const code::OperationRegistry& Operations() const noexcept { return operations_; }
  code::FunctionTable& Functions() noexcept { return functions_; }
  const code::FunctionTable& Functions() const noexcept { return functions_; }
  code::CodeStore& Code() noexcept { return code_; }
  const code::CodeStore& Code() const noexcept { return code_; }
  code::LiteralPool& Literals() noexcept { return literals_; }
  const code::LiteralPool& Literals() const noexcept { return literals_; }

  code::CapturePlanPool& CapturePlans() noexcept { return capture_plans_; }
  const code::CapturePlanPool& CapturePlans() const noexcept { return capture_plans_; }

  /// @brief Scratch words for a single synchronous Bclosure call. The constructor roots the captures.
  std::span<runtime::Value> ClosureBuffer() noexcept { return closure_buffer_; }

  /// @brief Returns the program's code and tables with the current allocated global count.
  code::ProgramContext GetContext() & noexcept;

  /// @brief Returns the stack used by instruction handlers.
  /// Pass the current activation's base to operations that inspect or remove temporaries.
  OperandStack& Operands() noexcept { return operands_; }
  const OperandStack& Operands() const noexcept { return operands_; }

  GlobalVariables& Globals() noexcept { return globals_; }
  const GlobalVariables& Globals() const noexcept { return globals_; }

  /// @brief Returns a runtime cell for an ID verified against this VM's global table.
  const runtime::NativeGlobal& NativeGlobal(code::NativeGlobalId id) const noexcept;

  ActivationStack& Frames() noexcept { return frames_; }
  const ActivationStack& Frames() const noexcept { return frames_; }

  /// @brief Sets IP to an instruction boundary in verified code or to the reserved EOF entry.
  void SetIp(code::CodeIndex position) noexcept { ip_ = position; }

  /// @brief Source of the instruction being handled, or nullptr for synthetic code or no active frame.
  /// The borrowed position remains valid for the lifetime of the VM.
  const code::SourcePosition* CurrentSource() const noexcept;

  /// @brief Publishes current operands, locals and allocated globals before a custom handler calls the runtime.
  /// Requires ownership of the initialized runtime. Native adapters and EOF callbacks publish automatically at entry.
  /// After changing the live range inside borrowed host code, republish before any further possible GC.
  void PublishRoots() noexcept { values_.PublishRoots(); }

  /// @brief Checks a published bytecode entry. Only the main module requires the two-argument form.
  ModuleEntry CheckModuleEntry(code::FunctionId function, bool require_main_arity = false) const;

  /// @brief Executes a published module indefinitely, invoking on_finished at EOF after each root return.
  ///
  /// The entry declares zero or two arguments. The VM initializes both argument slots to Lama zero
  /// for a two-argument entry and reuses them across EOF restarts.
  /// The callback receives a live const reference to the result slot, which remains a GC root during the call.
  /// It may capture host state and invoke GC, but must not mutate the VM's operand stack or frames.
  /// If it allocates more global slots, call @ref lama::execution::Vm::PublishRoots before invoking the runtime again.
  /// If it returns, the result is dropped and the current published version of entry starts in a new root frame.
  /// If it throws, its exception propagates unchanged; all exits clear frames and restore sp to the origin.
  /// The callable is borrowed for this invocation; callback dispatch does not allocate memory.
  /// @throws lama::diagnostics::Error For an invalid entry or signature, recursive entry, another runtime owner,
  /// insufficient stack space or a handler failure.
  template <typename Callback>
  [[noreturn]] void RunModule(code::FunctionId entry, Callback&& on_finished);

  /// @brief Invokes the completion callback and restarts the module if it returns; called only by EOF.
  void FinishModule();

  /// @brief Reads the declared fields of the current verified instruction and advances IP.
  template <code::NativeOperand... Fields>
  auto Take(code::Operands<Fields...> operands) noexcept;

  /// @brief Reads one native field in an extension handler with a runtime-defined layout.
  template <code::NativeOperand T>
  T Take() noexcept;

  /// @brief Calls the current bytecode or native target; bytecode calls add an activation and return through END.
  /// Requires a published plain target and matching arity. @ref lama::code::PublishFunctions checks core CALLs.
  /// Extension handlers must ensure these preconditions themselves.
  void Call(code::FunctionId function, std::uint32_t argument_count);

  /// @brief Resolves the closure below the arguments, checks its arity and consumes both.
  /// Extension handlers must use closures from this VM and preserve their function IDs and capture counts.
  void CallClosure(std::uint32_t argument_count);

  std::span<const runtime::Value> Values() const noexcept { return values_.Values(); }
  std::span<const Activation> Activations() const noexcept { return frames_.Frames(); }

 private:
  using CompletionHandler = void (*)(void*, const runtime::Value&);

  [[noreturn]] void RunModuleImpl(code::FunctionId entry, void* context, CompletionHandler on_finished);
  void CleanupExecution() noexcept;

  void Invoke(const code::FunctionEntry::Target& target, std::span<runtime::Value> slots, std::uint32_t argument_count);
  code::OpId TakeOpcode() noexcept;
  void AddEntryFrame(diagnostics::Error& error, diagnostics::Stage stage, code::FunctionId function,
                     std::optional<code::CodeIndex> entry) const;
  void AddExecutionFrames(diagnostics::Error& error) const;
  [[noreturn]] void ReportInternal(const char* reason) const;

  code::OperationRegistry operations_;
  code::FunctionTable functions_;
  code::CodeStore code_;
  code::LiteralPool literals_;
  code::CapturePlanPool capture_plans_;
  std::vector<runtime::Value> closure_buffer_;
  std::span<const runtime::NativeGlobal> native_globals_;
  runtime::RuntimeContext runtime_;
  ValueStorage values_;
  OperandStack operands_;
  GlobalVariables globals_;
  ActivationStack frames_;
  runtime::NativeScratch native_scratch_;
  code::CodeIndex ip_;
  code::FunctionId start_function_;
  void* completion_context_{};
  CompletionHandler on_finished_{};
};

inline const runtime::NativeGlobal& Vm::NativeGlobal(code::NativeGlobalId id) const noexcept {
  return native_globals_[id.value];
}

inline code::ProgramContext Vm::GetContext() & noexcept {
  return {.code = code_,
          .functions = functions_,
          .literals = literals_,
          .capture_plans = capture_plans_,
          .allocated_global_count = globals_.Size(),
          .closure_buffer_capacity = static_cast<std::uint32_t>(closure_buffer_.size()),
          .native_globals = native_globals_};
}

inline void Vm::Call(code::FunctionId function, std::uint32_t argument_count) {
  const auto slots = operands_.Arguments(argument_count, frames_.Current().base);
  Invoke(functions_.GetUnsafe(function).target, slots, argument_count);
}

inline void Vm::Invoke(const code::FunctionEntry::Target& target, std::span<runtime::Value> slots,
                       std::uint32_t argument_count) {
  if (const auto* native = std::get_if<runtime::NativeAdapter>(&target)) {
    operands_.ApplyRuntimeToSlots(slots, [this, adapter = *native, argument_count](std::span<runtime::Value> inputs) {
      return adapter(native_scratch_.Arguments(inputs.first(argument_count)));
    });
    return;
  }
  const auto entry = *std::get_if<code::BytecodeFunction>(&target)->entry_ip;
  frames_.Enter(entry, slots.size(), ip_);
  ip_ = entry;
}

template <code::NativeOperand... Fields>
inline auto Vm::Take(code::Operands<Fields...> operands) noexcept {
  const auto fields = operands.ReadUnsafe(code_.Bytes().data() + ip_.value);
  ip_.value += operands.byte_size;
  return fields;
}

template <code::NativeOperand T>
inline T Vm::Take() noexcept {
  return std::get<0>(Take(code::Operands<T>{}));
}

template <typename Callback>
[[noreturn]] void Vm::RunModule(code::FunctionId entry, Callback&& on_finished) {
  auto callback = [&](const runtime::Value& result) { on_finished(result); };
  RunModuleImpl(entry, &callback, [](void* context, const runtime::Value& result) {
    (*static_cast<decltype(callback)*>(context))(result);
  });
}

}  // namespace lama::execution
